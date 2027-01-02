#!/usr/bin/env python3
"""Isolated pinned ESP-DSP ANSI global-table lifecycle research on GNU Linux x86_64."""
import argparse
import json
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from build_qualification import verify_checkout, git_text
from audit_qualification import Rejected, require, read_local, sha, git_blob
from qualify_esp_dsp import vendor_identity, ANSI, COMMON
from qualify_esp_dsp_host import (ROOT, SHIMS, BASE, paths, pinned_headers, environment,
                                  run, compiler, observe_dependencies)

HARNESS = "qualification/esp-dsp-host/host_table_lifecycle.cpp"
TOOL = "tools/qualify_esp_dsp_table_lifecycle.py"
KIND = "esp-dsp-host-ansi-global-table-lifecycle-research"
CONTRACTS = "firmware/components/contracts/include/"
HEADERS = (CONTRACTS + "luma/contracts/result.hpp", "firmware/main/esp_dsp_table_owner.hpp")
FIRST = (TOOL, HARNESS, *HEADERS, "tools/qualify_esp_dsp_host.py", "tools/qualify_esp_dsp.py",
         "tools/build_qualification.py", "tools/audit_qualification.py",
         "tools/architecture_guard/native_symbols.py", "tools/architecture_guard/native_dependencies.py")
COUNTERS = ("checks", "observations", "init_calls", "transform_calls", "deinit_calls",
            "actual_inits", "actual_transforms", "actual_deinits", "reentry_groups")
# Each scenario is a fresh process; actual calls below count the admitted
# adapter operations, separately from the deliberate raw foreign fixture.
SCENARIOS = {
    "normal":             (102, 14, 2, 3, 2, 2, 3, 2, 21),
    "foreign_caller":    (9, 1, 0, 0, 0, 0, 0, 0, 0),
    "foreign_allocated": (9, 1, 0, 0, 0, 0, 0, 0, 0),
    "init_false_success":(9, 2, 1, 0, 0, 0, 0, 0, 0),
    "init_failure":      (9, 1, 1, 0, 0, 1, 0, 0, 0),
    "foreign_drift":     (12, 3, 1, 0, 0, 1, 0, 0, 0),
    "size_drift":        (10, 3, 1, 0, 0, 1, 0, 0, 0),
    "post_drift":        (11, 4, 1, 1, 0, 1, 1, 0, 0),
    "transform_fault":   (11, 3, 1, 1, 0, 1, 1, 0, 0),
    "close_fault":       (10, 4, 1, 0, 1, 1, 0, 0, 0),
}


def source_observations(source):
    report = {}
    for rel in FIRST:
        raw = read_local(source, rel, 1024 * 1024)
        blob = git_text(source, "rev-parse", "HEAD:" + rel)
        require(git_blob(raw) == blob, "first-party input mismatch: " + rel)
        report[rel] = {"git_blob": blob, "sha256": sha(raw)}
    return report


def parse_result(stdout, scenario):
    def unique(pairs):
        result = {}
        for name, value in pairs:
            require(name not in result, "duplicate lifecycle receipt key")
            result[name] = value
        return result

    body = json.loads(stdout, object_pairs_hook=unique)
    require(isinstance(body, dict) and set(body) == set(COUNTERS) | {
        "scenario", "quarantined", "owner_bytes", "status"}, "lifecycle receipt schema")
    require(body["scenario"] == scenario and body["status"] == "PASS" and
            body["quarantined"] is (scenario != "normal"), "lifecycle result")
    require(all(type(body[k]) is int and body[k] == v
                for k, v in zip(COUNTERS, SCENARIOS[scenario])), "exact lifecycle counters")
    require(type(body["owner_bytes"]) is int and 1024 <= body["owner_bytes"] <= 1152,
            "host resident owner cost observation")
    return body


def qualification(source, source_commit, dsp, out, cc_name, cxx_name):
    paths(source, dsp, out)
    require(platform.system() == "Linux" and platform.machine() == "x86_64", "Linux x86_64 host only")
    identity = verify_checkout(source, source_commit)
    vendor = vendor_identity(dsp)
    headers = pinned_headers(dsp)
    first = source_observations(source)
    vendor_files = {**vendor["selected_inputs"], **headers}
    env, steps = environment(), []
    with tempfile.TemporaryDirectory(prefix="luma-host-table-", dir=out.parent) as tmp:
        work = Path(tmp).resolve()
        shim = work / "shim"
        shim.mkdir()
        for name, contents in SHIMS.items():
            (shim / name).write_bytes(contents)
        cc, c_id = compiler(cc_name, work, env, steps)
        cxx, cxx_id = compiler(cxx_name, work, env, steps)
        require(c_id["full_version"] == cxx_id["full_version"] and c_id["target"] == cxx_id["target"],
                "paired host GCC/G++ toolchain required")
        inc = ["-I", str(shim), "-I", str(dsp / "modules/common/include"), "-I", str(dsp / "modules/fft/include"),
               "-I", str(source / CONTRACTS), "-I", str(source / "firmware/main")]
        units = (
            ("ansi", cc, dsp / ANSI, ["-std=gnu11", "-D_esp_dsp_H_"],
             ["vendor/" + ANSI, "vendor/modules/common/include/dsp_tests.h", "vendor/modules/common/include/dsp_types.h",
              "vendor/modules/fft/include/dsps_fft2r.h", "shim/sdkconfig.h", "shim/esp_idf_version.h", "shim/esp_attr.h"]),
            ("common", cxx, dsp / COMMON, ["-std=c++20", "-fno-exceptions", "-fno-rtti"],
             ["vendor/" + COMMON, "vendor/modules/common/include/dsp_common.h"]),
            ("harness", cxx, source / HARNESS, ["-std=c++20", "-fno-exceptions", "-fno-rtti"],
             ["source/" + p for p in (HARNESS, *HEADERS)] + ["vendor/modules/fft/include/dsps_fft2r.h"]),
        )
        dependencies, dependency_occurrences, outputs, objects = {}, {}, {}, []
        for name, comp, src, flags, expected in units:
            obj, dep = work / (name + ".o"), work / (name + ".d")
            run([comp, *BASE, *flags, *inc, "-MMD", "-MF", dep, "-c", src, "-o", obj], work, env, steps)
            dependency_occurrences[name] = {}
            dependencies[name] = observe_dependencies(dep, expected, source, dsp, shim, vendor_files, first,
                                                      dependency_occurrences[name])
            outputs[obj.name] = sha(obj.read_bytes())
            outputs[dep.name] = sha(dep.read_bytes())
            objects.append(obj)
        executable = work / "host_table_lifecycle_not_product"
        run([cxx, *BASE, "-no-pie", "-Wl,--gc-sections", *objects, "-lm", "-o", executable], work, env, steps)
        outputs[executable.name] = sha(executable.read_bytes())
        results = []
        for scenario in SCENARIOS:
            stdout, stderr = run([executable, scenario], work, env, steps, timeout=120)
            require(not stderr, "unexpected lifecycle execution stderr (including sanitizer findings)")
            results.append(parse_result(stdout, scenario))
        require(len({r["owner_bytes"] for r in results}) == 1, "owner size changed between scenarios")
        require(verify_checkout(source, identity["commit"]) == identity and source_observations(source) == first and
                vendor_identity(dsp) == vendor and pinned_headers(dsp) == headers, "input identity changed during research")
        report = {"schema": 1, "kind": KIND, "status": "PASS", "source_checkout": identity, "dsp_checkout": vendor,
                  "first_party_inputs": first, "vendor_headers": headers, "checkout_unchanged": True,
                  "host": {"system": platform.system(), "machine": platform.machine(), "python": platform.python_version(),
                           "c": c_id, "cxx": cxx_id},
                  "host_shim_sha256": {name: sha(value) for name, value in SHIMS.items()},
                  "unused_vendor_test_umbrella_guard": "_esp_dsp_H_ defined only on ANSI C",
                  "non_system_compiler_dependencies": dependencies, "steps": steps,
                  "non_system_dependency_occurrences": dependency_occurrences, "outputs_sha256": outputs,
                  "scenarios": results, "actual_backend_execution": "HOST_ANSI_ONLY",
                  "sanitizers": ["address", "undefined"], "leak_detection_enabled": True,
                  "physical": "NOT_RUN", "hardware_performance": "NOT_RUN", "ae32_execution": "NOT_RUN",
                  "product_composition": "NOT_RUN", "license_release_approval": "NOT_RUN", "sdk_config_native_abi": "NOT_RUN",
                  "flash_authorized": False, "network_used": False,
                  "limitations": ["Process-wide first-party owner candidate exercised only in single-threaded serialized caller domain.",
                                  "No native task locking, external drain, AE32, real audio, full Q15, or end-to-end spectral proof.",
                                  "Vendor internal allocation flag is host source observation, not approved public native ABI.",
                                  "Permanent resident host storage size is not an ESP32 resource budget or release admission.",
                                  "Source-specific stale pointer behavior; no dereference after retirement; direct foreign operations only in isolated tests."]}
        raw = (json.dumps(report, indent=2, sort_keys=True, allow_nan=False) + "\n").encode("utf-8")
        staging = work / "receipt.json"
        staging.write_bytes(raw)
        os.link(staging, out)
    print("ESP-DSP host ANSI table lifecycle research PASS (no ESP32 or product execution)")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source-root", required=True, type=Path)
    p.add_argument("--source-commit", required=True)
    p.add_argument("--esp-dsp", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    p.add_argument("--cc", default="gcc")
    p.add_argument("--cxx", default="g++")
    args = p.parse_args()
    try:
        require(args.output.is_absolute() and not args.output.is_symlink(), "absolute non-symlink output required")
        qualification(args.source_root.resolve(strict=True), args.source_commit, args.esp_dsp.resolve(strict=True),
                      args.output.resolve(), args.cc, args.cxx)
    except (OSError, ValueError, Rejected, subprocess.SubprocessError) as exc:
        print("ESP-DSP host ANSI table lifecycle research rejected:", exc, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
