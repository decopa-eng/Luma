#!/usr/bin/env python3
"""Local experiment only: exact EV155 versus optional narrow accumulation."""
import argparse
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import platform
import shutil
import statistics
import subprocess
import sys

BASE = Path(__file__).resolve().parent
EV155 = "4bdd48447b079c585929e764e13e750cf45fd61c"
HEADER_PATH = Path("firmware/components/render/include/luma/render/power_governor.hpp")
TEST_PATH = Path("tests/unit/power_governor_test.cpp")
BASE_HEADER = "fc1f913f4d8e420f19b9f08ae4a9d60b19e467d8"
BASE_TEST = "97f2fc1ddf223bbd3c5189252a83b5d41de6a0ea"
CXX_FLAGS = ["-std=c++20", "-Os", "-fno-exceptions", "-fno-rtti", "-Wall", "-Wextra",
             "-Wconversion", "-Wsign-conversion", "-Werror"]
SAN_FLAGS = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-sanitize-recover=all"]
KEYS = {(n, p, m) for n in (1, 30, 150, 300, 1000) for p in (1, 2) if p <= n
        for m in ("estimate", "unchanged", "limited")}


def invoke(argv, *, path=None):
    argv = [str(v) for v in argv]
    print("+", " ".join(argv), flush=True)
    result = subprocess.run(argv, check=True, text=True, stdout=subprocess.PIPE, stderr=None)
    if path is not None:
        path.write_text(result.stdout, encoding="utf-8")
    return result.stdout


def git_blob(path):
    bytes_ = path.read_bytes()
    return hashlib.sha1(b"blob " + str(len(bytes_)).encode() + b"\0" + bytes_).hexdigest()


def parsed_rows(raw):
    rows = {}
    for r in csv.DictReader(io.StringIO(raw)):
        key = (int(r["pixels"]), int(r["ports"]), r["mode"])
        if key in rows:
            raise RuntimeError(f"Duplicate row {key}")
        i, ns = int(r["iterations"]), int(r["elapsed_ns"])
        if i < 1 or ns < 1:
            raise RuntimeError(f"Invalid measured row {key}")
        rows[key] = (i, ns, int(r["timed_checksum"]), int(r["verify_checksum"]))
    if rows.keys() != KEYS:
        raise RuntimeError(f"Unmatched case set: {rows.keys() ^ KEYS}")
    return rows


def required(name):
    path = shutil.which(name)
    if path is None:
        raise RuntimeError(f"Required local tool unavailable: {name}")
    return path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--source", type=Path, required=True, help="clean checkout at exact EV155")
    ap.add_argument("--out", type=Path, required=True, help="new directory for all raw results")
    ap.add_argument("--compiler", action="append", default=None, help="repeat; default g++ and clang++")
    ap.add_argument("--pairs", type=int, default=5)
    ap.add_argument("--pixel-ops", type=int, default=2000000)
    args = ap.parse_args()
    if args.pairs < 3 or args.pixel_ops < 100000 or args.pixel_ops > 20000000:
        ap.error("at least 3 alternating pairs and 100000-20000000 pixel-ops required")
    source = args.source.resolve()
    out = args.out.resolve()
    if invoke(["git", "-C", source, "rev-parse", "HEAD"]).strip() != EV155:
        raise RuntimeError("Source commit must be exact EV155")
    if invoke(["git", "-C", source, "status", "--porcelain", "--untracked-files=no"]).strip():
        raise RuntimeError("Tracked source checkout is modified")
    for f, expected in ((source/HEADER_PATH, BASE_HEADER), (source/TEST_PATH, BASE_TEST),
                        (BASE/"baseline/include/luma/render/power_governor.hpp", BASE_HEADER),
                        (BASE/"baseline/power_governor_test.cpp", BASE_TEST)):
        if git_blob(f) != expected:
            raise RuntimeError(f"Git blob integrity mismatch: {f}")
    # No dependency installation, network access, target tooling or hardware.
    cxx = [required(c) for c in (args.compiler or ["g++", "clang++"])]
    size, nm, objdump = [required(v) for v in ("size", "nm", "objdump")]
    out.mkdir(parents=True, exist_ok=False)
    metadata = {"source_commit": EV155, "baseline_header_blob": BASE_HEADER, "baseline_test_blob": BASE_TEST,
                "candidate_header_blob": git_blob(BASE/"candidate/include/luma/render/power_governor.hpp"),
                "test_draft_blob": git_blob(BASE/"tests/unit/power_governor_test.cpp"),
                "benchmark_blob": git_blob(BASE/"benchmark.cpp"),
                "host": platform.platform(), "machine": platform.machine(), "python": sys.version,
                "cpu_count": os.cpu_count(), "pairs": args.pairs, "pixel_ops": args.pixel_ops,
                "common_flags": CXX_FLAGS, "unit_sanitizers": SAN_FLAGS}
    cpuinfo = Path("/proc/cpuinfo")
    if cpuinfo.exists():
        metadata["cpu_model"] = next((line for line in cpuinfo.read_text().splitlines()
                                      if line.startswith("model name")), "unavailable")
    (out/"metadata.json").write_text(json.dumps(metadata, indent=2)+"\n", encoding="utf-8")
    includes = [str(source/"firmware/components"/name/"include")
                for name in ("contracts", "render", "domain", "effects")]
    common = CXX_FLAGS + [flag for directory in includes for flag in ("-I", directory)]
    draft = BASE/"tests/unit/power_governor_test.cpp"
    for index, compiler in enumerate(cxx):
        folder = out/f"compiler-{index}"
        folder.mkdir()
        invoke([compiler, "--version"], path=folder/"version.txt")
        executables = {}
        for variant in ("baseline", "candidate"):
            target = folder/variant
            target.mkdir()
            overlay = BASE/variant/"include"
            flags = ["-I", str(overlay)] + common
            unit = target/"unit"
            invoke([compiler, *flags, *SAN_FLAGS, draft, "-o", unit])
            invoke([unit], path=target/"unit.txt")
            obj = target/"benchmark.o"
            invoke([compiler, *flags, "-fstack-usage", "-c", BASE/"benchmark.cpp", "-o", obj])
            exe = target/"benchmark"
            invoke([compiler, "-Os", obj, "-o", exe])
            for tool, flags_ in ((size, ["-A"]), (nm, ["-S", "--size-sort", "--demangle"]),
                                 (objdump, ["-drC"])):
                invoke([tool, *flags_, obj], path=target/(Path(tool).name+".txt"))
            if not list(target.glob("*.su")):
                raise RuntimeError(f"Compiler produced no usable stack report: {target}")
            executables[variant] = exe
        # One untimed process per variant warms filesystem/code pages; its
        # checksums are still checked against every measured process.
        samples = {}
        warm = {}
        for variant, exe in executables.items():
            warm[variant] = parsed_rows(invoke([exe, args.pixel_ops], path=folder/f"warm-{variant}.csv"))
        for p in range(args.pairs):
            order = ("baseline", "candidate") if p%2==0 else ("candidate", "baseline")
            pair = {}
            for variant in order:
                rows = parsed_rows(invoke([executables[variant], args.pixel_ops],
                                          path=folder/f"pair-{p}-{variant}.csv"))
                pair[variant] = rows
            for key in KEYS:
                old, new = pair["baseline"][key], pair["candidate"][key]
                # Same number of operations, timed checksum, and independent
                # complete-byte verification checksum; timing never compared as
                # a correctness field. Also ensure deterministic repeats.
                stable = lambda row: (row[0], row[2], row[3])
                if stable(old) != stable(new) or stable(old) != stable(warm["baseline"][key]) or \
                   stable(new) != stable(warm["candidate"][key]):
                    raise RuntimeError(f"Behavior/checksum mismatch at {key} pair {p}")
                samples.setdefault(key, []).append((old[1]/old[0], new[1]/new[0]))
        with (folder/"summary.csv").open("w", encoding="utf-8", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(["pixels", "ports", "mode", "baseline_median_ns", "candidate_median_ns",
                             "median_paired_ratio", "min_ratio", "max_ratio", "pairs"])
            for key, times in sorted(samples.items()):
                a, b = zip(*times)
                ratios = [n/o for o, n in times]
                writer.writerow([*key, statistics.median(a), statistics.median(b),
                                 statistics.median(ratios), min(ratios), max(ratios), len(times)])
        print(f"{compiler}: {len(samples)} cases; checksum equality across {args.pairs} pairs. Review raw timings, stack and object disassembly.", flush=True)


if __name__ == "__main__":
    main()
