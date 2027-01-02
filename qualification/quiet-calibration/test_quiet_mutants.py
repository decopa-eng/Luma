#!/usr/bin/env python3
"""Compile/run independent synthetic semantic mutations; no actual microphone."""
import argparse
import pathlib
import subprocess
import tempfile

CASES = (
    ("warmup shortened", "s.end_us - start_ < policy_.warmup_us",
     "s.end_us - start_ < policy_.warmup_us / 2U", 1),
    ("consent ignored", "return g.consent && g.epoch", "return g.epoch", 6),
    ("observation epoch ignored", "s.epoch != grant_.epoch || !s.end_us", "!s.end_us", 11),
    ("freshness off by one", "now - s.end_us >= policy_.max_age_us",
     "now - s.end_us > policy_.max_age_us", 12),
    ("missing hop accepted", "s.first_sample - last_stamp_.first_sample != contracts::audio_hop",
     "s.first_sample - last_stamp_.first_sample > 2U * contracts::audio_hop", 15),
    ("single raw clipped sample accepted", "if (o.clipped) return reject",
     "if (o.clipped > 1) return reject", 21),
    ("quiet peak limit relaxed", "o.peak > policy_.quiet_peak_limit",
     "o.peak > std::uint32_t{policy_.quiet_peak_limit} + 1U", 23),
    ("capacity denied one too early", "if (count_ == max_observations)",
     "if (count_ + 1U == max_observations)", 24),
    ("floor policy ignored", "if (floor > policy_.floor_limit)", "if (floor > 32768U)", 29),
    ("wrong percentile convention", "static_cast<std::uint32_t>(count_) + 99U",
     "static_cast<std::uint32_t>(count_)", 3),
    ("half-window drift ignored", "diff > policy_.max_half_mean_delta", "diff > 32768U", 29),
)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", required=True, type=pathlib.Path)
    p.add_argument("--compiler", required=True)
    p.add_argument("--msvc", action="store_true")
    args = p.parse_args()
    root = args.root.resolve(strict=True)
    q = root / "qualification/quiet-calibration"
    original = (q / "quiet_calibration.hpp").read_text(encoding="utf-8")
    test = (q / "test_quiet_calibration.cpp").read_bytes()
    inc = root / "firmware/components/contracts/include"
    with tempfile.TemporaryDirectory(prefix="luma-quiet-mutants-") as tmp:
        w = pathlib.Path(tmp)
        # The test's quote include must resolve only the mutated sibling file.
        (w / "test_quiet_calibration.cpp").write_bytes(test)
        for label, anchor, replacement, code in CASES:
            if original.count(anchor) != 1:
                raise ValueError("missing or ambiguous anchor: " + label)
            (w / "quiet_calibration.hpp").write_text(original.replace(anchor, replacement), encoding="utf-8")
            binary = w / ("probe.exe" if args.msvc else "probe")
            if args.msvc:
                cmd = [args.compiler, "/nologo", "/std:c++20", "/O2", "/W4", "/WX",
                       "/permissive-", "/EHs-c-", "/GR-", "/I"+str(inc),
                       str(w/"test_quiet_calibration.cpp"), "/Fe:"+str(binary)]
            else:
                cmd = [args.compiler, "-std=c++20", "-Os", "-fno-exceptions", "-fno-rtti",
                       "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion", "-Werror",
                       "-pedantic", "-I", str(inc), str(w/"test_quiet_calibration.cpp"), "-o", str(binary)]
            subprocess.run(cmd, cwd=w, check=True, timeout=60)
            r = subprocess.run([str(binary)], capture_output=True, text=True, timeout=30)
            if r.returncode != code or r.stderr.strip() != f"assertion {code}":
                raise ValueError(f"{label}: expected {code}, got {r.returncode}/{r.stderr!r}")
            print(f"{label}: rejected (exit {code})", flush=True)
    print(f"quiet calibration: {len(CASES)} exact-exit mutants PASS")


if __name__ == "__main__":
    main()

