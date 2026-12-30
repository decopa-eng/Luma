#!/usr/bin/env python3
"""Compile exact, local, single-source controls; require explicit assertion rejection."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


MUTANTS = {
    "insufficient_initial_capacity": (
        "buffer == NULL || capacity < 2U || extent > capacity",
        "buffer == NULL || extent > capacity",
    ),
    "approval_bypass": (
        "if (!first_octet_approved) {",
        "if (!first_octet_approved && extent == 0U) {",
    ),
    "exhausted_prefix_capacity": (
        "if (extent >= capacity || extent >= 5U) {",
        "if (extent >= 5U) {",
    ),
    "reject_valid_long_width": (
        "group < 4U; ++group",
        "group < 3U; ++group",
    ),
    "canonical_high_group_check": (
        "if (group != 0U && digit == 0U) {",
        "if (group != 0U && digit == 0U && extent == 0U) {",
    ),
    "extent_exceeds_frame_total": (
        "if (extent > frame_total) {",
        "if (extent > frame_total && extent == 0U) {",
    ),
    "stale_offset_commit": (
        "plan->read_offset != extent || extent >= capacity ||",
        "extent >= capacity ||",
    ),
    "zero_report_progress": (
        "if (read_result <= 0) {",
        "if (read_result < 0) {",
    ),
    "overreported_positive_count": (
        "if ((uintmax_t)read_result > (uintmax_t)plan->read_count) {",
        "if ((uintmax_t)read_result > (uintmax_t)plan->read_count && read_result == 1) {",
    ),
    "topic_exact_missing_count": (
        "result.read_count = target - extent;",
        "result.read_count = 2U;",
    ),
    "oversized_nonpublish_topic_branch": (
        "if ((buffer[0] & UINT8_C(0xf0)) != UINT8_C(0x30)) {",
        "if ((buffer[0] & UINT8_C(0xf0)) != UINT8_C(0x30) && fixed.frame_total == 0U) {",
    ),
    "topic_capacity_target_check": (
        "if (capacity - fixed.fixed_size < 2U || fixed.frame_total - fixed.fixed_size < 2U) {",
        "if (fixed.frame_total - fixed.fixed_size < 2U) {",
    ),
}


def run(command, cwd, env):
    return subprocess.run(command, cwd=cwd, env=env, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30)


def compile_and_run(compiler, source_dir, temp_dir, name, content, msvc):
    working = temp_dir / name
    working.mkdir()
    source = working / "mqtt_receive_prefix.c"
    source.write_text(content, encoding="utf-8", newline="\n")
    shutil.copyfile(source_dir / "mqtt_receive_prefix.h", working / "mqtt_receive_prefix.h")
    shutil.copyfile(source_dir / "test_mqtt_receive_prefix.c", working / "test_mqtt_receive_prefix.c")
    fixture = working / "test_mqtt_receive_prefix.c"
    output = working / "check.exe" if msvc else working / "check"
    env = os.environ.copy()
    if msvc:
        command = [compiler, "/nologo", "/std:c11", "/TC", "/W4", "/WX", "/O2",
                   str(source), str(fixture), "/Fe:" + str(output)]
    else:
        command = [compiler, "-std=c11", "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion",
                   "-Werror", "-pedantic", "-O1", "-g", "-fno-pie", "-no-pie", "-fsanitize=address,undefined",
                   "-fno-sanitize-recover=all", str(source), str(fixture), "-o", str(output)]
        env["ASAN_OPTIONS"] = "halt_on_error=1"
        env["UBSAN_OPTIONS"] = "halt_on_error=1"
    compiled = run(command, working, env)
    if compiled.returncode != 0:
        raise RuntimeError(f"{name}: compilation failed ({compiled.returncode})\n{compiled.stdout}")
    observed = run([str(output)], working, env)
    if "AddressSanitizer" in observed.stdout or "runtime error:" in observed.stdout:
        raise RuntimeError(f"{name}: unexpected sanitizer finding\n{observed.stdout}")
    return observed


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--source-dir", type=Path)
    source.add_argument("--root", type=Path)
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--msvc", action="store_true")
    args = parser.parse_args()
    source_dir = (args.source_dir if args.source_dir is not None else
                  args.root / "qualification" / "esp-mqtt-receive-prefix").resolve(strict=True)
    content = (source_dir / "mqtt_receive_prefix.c").read_text(encoding="utf-8")
    compiler = shutil.which(args.compiler)
    if compiler is None:
        raise RuntimeError("compiler not found")
    compiler = str(Path(compiler).resolve(strict=True))
    with tempfile.TemporaryDirectory(prefix="luma-receive-prefix-mutants-") as directory:
        temporary = Path(directory)
        baseline = compile_and_run(compiler, source_dir, temporary, "baseline", content, args.msvc)
        if baseline.returncode != 0 or "2863 deterministic assertions" not in baseline.stdout:
            raise RuntimeError(f"baseline failed ({baseline.returncode})\n{baseline.stdout}")
        print(baseline.stdout.strip())
        for name, (anchor, replacement) in MUTANTS.items():
            if content.count(anchor) != 1:
                raise RuntimeError(f"{name}: source anchor not unique")
            mutant = compile_and_run(compiler, source_dir, temporary, name,
                                     content.replace(anchor, replacement, 1), args.msvc)
            if mutant.returncode != 2 or "receive-prefix check failed at " not in mutant.stdout:
                raise RuntimeError(f"{name}: not explicit assertion rejection ({mutant.returncode})\n{mutant.stdout}")
            print(f"{name}: {mutant.stdout.strip()}")
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled receive-prefix mutants independently rejected")


if __name__ == "__main__":
    main()
