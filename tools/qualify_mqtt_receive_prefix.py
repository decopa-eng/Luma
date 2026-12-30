#!/usr/bin/env python3
"""Qualification of a bounded first-party MQTT prefix read-plan model, host only."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sys

sys.dont_write_bytecode = True
import run_host_qualification as h

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "qualification/esp-mqtt-receive-prefix"
MUTANTS = ROOT / "tests/qualification/test_mqtt_receive_prefix_mutants.py"


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source-commit", required=True)
    p.add_argument("--compiler", choices=("gcc", "clang"), required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args(argv)
    h.require(sys.platform == "linux", "Linux host required")
    h.require(args.output.is_absolute() and not os.path.lexists(args.output), "fresh absolute ZIP required")
    archive = args.output.parent.resolve(strict=True) / args.output.name
    h.require(not archive.is_relative_to(ROOT), "output outside checkout required")
    scratch = archive.parent / (archive.stem + "-work")
    scratch.mkdir(exist_ok=False)
    evidence = scratch / "evidence"
    evidence.mkdir()
    rows, tree = h.checkout(ROOT, args.source_commit)
    h.copy_verified(ROOT, None, rows)
    compiler = shutil.which(args.compiler)
    h.require(compiler, "required host C compiler unavailable")
    environment = h.environment()
    environment.update(ASAN_OPTIONS="detect_leaks=1:halt_on_error=1:abort_on_error=1",
                       UBSAN_OPTIONS="halt_on_error=1:print_stacktrace=1")
    inputs = {}
    for path in (PROJECT / "mqtt_receive_prefix.h", PROJECT / "mqtt_receive_prefix.c",
                 PROJECT / "test_mqtt_receive_prefix.c", PROJECT / "README.md", MUTANTS):
        key = path.relative_to(ROOT).as_posix()
        raw = path.read_bytes()
        inputs[key] = {"git_blob": rows[key][1], "sha256": hashlib.sha256(raw).hexdigest(), "bytes": len(raw)}
    executable = scratch / "receive-prefix"
    flags = ["-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion",
             "-Werror", "-fno-pie", "-no-pie", "-fsanitize=address,undefined",
             "-fno-sanitize-recover=all", "-fno-omit-frame-pointer"]
    steps = []
    def step(label, command, timeout):
        observation = h.run(command, ROOT, environment, evidence / (label + ".log"), timeout)
        steps.append(observation)
        return observation["status"] == "PASS"
    status = "FAIL"
    checks = None
    mutant_count = None
    try:
        version = step("compiler-version", [compiler, "--version"], 60)
        built = step("compile", [compiler, *flags, "-I"+str(PROJECT), str(PROJECT / "mqtt_receive_prefix.c"),
                                str(PROJECT / "test_mqtt_receive_prefix.c"), "-o", str(executable)], 240)
        if version and built:
            baseline_ok = step("direct-contract", [str(executable)], 180)
            baseline = (evidence / "direct-contract.log").read_text(encoding="utf-8", errors="replace")
            match = re.search(r"MQTT receive-prefix contract PASS: (\d+) deterministic assertions", baseline)
            checks = int(match[1]) if match else None
            mutation_ok = step("compiled-mutants", [sys.executable, "-B", str(MUTANTS), "--root", str(ROOT),
                                                     "--compiler", compiler], 2100)
            mutation_log = (evidence / "compiled-mutants.log").read_text(encoding="utf-8", errors="replace")
            match = re.search(r"(\d+)/(\d+) compiled receive-prefix mutants independently rejected", mutation_log)
            if match and match[1] == match[2] and int(match[1]) > 0:
                mutant_count = int(match[1])
            if baseline_ok and checks and mutation_ok and mutant_count:
                status = "PASS"
    finally:
        unchanged = h.checkout(ROOT, args.source_commit) == (rows, tree)
        h.copy_verified(ROOT, None, rows)
        if not unchanged:
            status = "FAIL"
        receipt = {"schema": 1, "kind": "first-party-bounded-receive-prefix-host-contract-only",
                   "source_commit": args.source_commit, "source_tree": tree, "source_unchanged": unchanged,
                   "compiler": compiler, "flags": flags, "input_identities": inputs, "steps": steps,
                   "status": status, "assertions": checks, "compiled_mutants_rejected": mutant_count,
                   "native_runtime": "NOT RUN", "vendor_receive_path": "NOT RUN", "network": "NOT RUN",
                   "physical": "NOT RUN", "flash_authorized": False}
        (evidence / "prefix_receipt.json").write_text(json.dumps(receipt, indent=2, sort_keys=True)+"\n", encoding="utf-8")
        h.evidence_zip(evidence, archive)
        print(json.dumps({"status": status, "assertions": checks, "compiled_mutants_rejected": mutant_count,
                          "archive": str(archive)}))
    return 0 if status == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
