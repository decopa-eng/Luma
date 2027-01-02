#!/usr/bin/env python3
"""Separate host-only ThreadSanitizer experiment; never run a native SDK or device."""
import argparse
import json
import os
from pathlib import Path
import shutil
import sys

sys.dont_write_bytecode = True
import run_host_qualification as h

TESTS = {
    "producer-exit": ("mqtt_native_producer_exit_witness_test.cpp", "MQTT portable producer-exit witness tests passed"),
    "mailbox": ("mqtt_retirement_mailbox_test.cpp", "retirement mailbox checks"),
    "executor": ("mqtt_retirement_executor_test.cpp", "retirement executor checks"),
    "anchor": ("mqtt_retirement_worker_anchor_test.cpp", "retirement worker anchor checks"),
}
ROOT = Path(__file__).resolve().parents[1]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args(argv)
    h.require(sys.platform == "linux", "Linux host required")
    h.require(args.output.is_absolute() and not os.path.lexists(args.output),
              "new absolute output ZIP required")
    archive = args.output.parent.resolve(strict=True) / args.output.name
    h.require(not archive.is_relative_to(ROOT), "output outside checkout required")
    scratch = archive.parent / (archive.stem + "-work")
    scratch.mkdir(exist_ok=False)
    evidence = scratch / "evidence"
    evidence.mkdir()
    source = ROOT
    rows, tree = h.checkout(source, args.source_commit)
    h.copy_verified(source, None, rows)
    compiler = shutil.which("g++")
    h.require(compiler is not None, "required GCC unavailable")
    env = h.environment()
    env["TSAN_OPTIONS"] = "halt_on_error=1:exitcode=66"
    # This instrumentation is separate from production -Os and ASan/UBSan.
    # No kernel settings, ASLR, runner privilege, or sanitizer policy changes.
    flags = ["-std=c++20", "-O1", "-g", "-fno-exceptions", "-fno-rtti", "-pthread",
             "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion", "-Werror",
             "-fsanitize=thread", "-fno-omit-frame-pointer", "-fPIE", "-pie"]
    includes = ["firmware/main", "firmware/components/contracts/include",
                "firmware/components/network/include", "firmware/components/platform/include"]
    common = [compiler, *flags, *("-I" + str(source / p) for p in includes)]
    version = h.run([compiler, "--version"], source, env, evidence / "compiler-version.log", 60)
    results = {}
    for label, (file_name, marker) in TESTS.items():
        exe = scratch / label
        test = source / "firmware/main/tests" / file_name
        built = h.run([*common, str(test), "-o", str(exe)], source, env,
                      evidence / (label + "-build.log"), 240)
        rec = {"build": built, "execution": "NOT RUN", "status": "FAIL"}
        if built["status"] == "PASS":
            run = h.run([str(exe)], source, env, evidence / (label + "-tsan.log"), 180)
            rec["execution"] = run
            log = (evidence / (label + "-tsan.log")).read_text(encoding="utf-8", errors="replace")
            if "FATAL: ThreadSanitizer: unexpected memory mapping" in log:
                rec.update(status="NOT RUN", reason="ThreadSanitizer failed during runtime initialization")
            elif (run["status"] == "PASS" and marker in log and
                  "WARNING: ThreadSanitizer" not in log and "FATAL: ThreadSanitizer" not in log):
                rec.update(status="PASS")
        results[label] = rec
    unchanged = h.checkout(source, args.source_commit) == (rows, tree)
    h.copy_verified(source, None, rows)
    status = "PASS" if unchanged and version["status"] == "PASS" and all(
        rec["status"] == "PASS" for rec in results.values()) else "FAIL"
    receipt = {"schema": 1, "kind": "isolated-host-thread-sanitizer-probe", "status": status,
               "source_commit": args.source_commit, "source_tree": tree, "source_unchanged": unchanged,
               "compiler": compiler, "compiler_version": version, "flags": flags,
               "tsan_options": env["TSAN_OPTIONS"], "tests": results, "native": "NOT RUN",
               "network": "NOT RUN", "physical": "NOT RUN", "flash_authorized": False}
    (evidence / "thread_receipt.json").write_text(json.dumps(receipt, indent=2, sort_keys=True) + "\n",
                                                encoding="utf-8")
    h.evidence_zip(evidence, archive)
    print(json.dumps({"status": status, "tests": {key: rec["status"] for key, rec in results.items()},
                      "archive": str(archive)}), flush=True)
    return 0 if status == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
