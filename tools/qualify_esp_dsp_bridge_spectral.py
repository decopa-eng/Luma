#!/usr/bin/env python3
"""Separate actual host ANSI through typed workspace bridge; compare retained direct and owned controls."""
import argparse
import json
import os
from pathlib import Path
import platform
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
from build_qualification import verify_checkout, git_text
from audit_qualification import Rejected, require, read_local, sha, git_blob
from qualify_esp_dsp import vendor_identity, ANSI, COMMON
from qualify_esp_dsp_host import (SHIMS, BASE, paths, pinned_headers, environment,
                                  run, compiler, observe_dependencies)
from qualify_esp_dsp_spectral import (FIRST as CONTROL_FIRST, HEADERS, OWNER_HEADER,
                                      CONTRACTS, AUDIO, parse_result,
                                      source_observations as control_observations)
from compare_esp_dsp_spectral_owner import (compare_receipts as compare_controls,
                                            load_receipt)

HARNESS = "qualification/esp-dsp-host/host_bridge_spectral_parity.cpp"
BRIDGE_HEADER = "qualification/esp-dsp/owner_workspace_bridge.hpp"
TOOL = "tools/qualify_esp_dsp_bridge_spectral.py"
EXTRA_FIRST = (TOOL, HARNESS, BRIDGE_HEADER)
FIRST = (*CONTROL_FIRST, *EXTRA_FIRST)
BRIDGE_KIND = "esp-dsp-host-ansi-typed-workspace-bridge-spectral-research"
BRIDGE_MODE = "HOST_ANSI_THROUGH_EXPLICIT_TYPED_WORKSPACE_BRIDGE"


def source_observations(source):
    report = control_observations(source)
    for rel in EXTRA_FIRST:
        raw = read_local(source, rel, 1024 * 1024)
        blob = git_text(source, "rev-parse", "HEAD:" + rel)
        require(git_blob(raw) == blob, "first-party input mismatch: " + rel)
        report[rel] = {"git_blob": blob, "sha256": sha(raw)}
    return report


def parse_lifecycle(lifecycle):
    ints = {"generation": 1, "initializations": 1, "retirements": 1, "observations": 52,
            "bridge_attempts": 36, "idle_scratch_checks": 36, "bridge_payload_bytes": 2048,
            "canonical_workspace_bytes": 2048, "bridge_alignment": 16, "bridge_bytes": 2064}
    truth = {"stale_token_rejected": True, "typed_workspace_canaries": True,
             "bridge_object_canaries": True, "raw_scalar_canaries": False,
             "embedded_table_canary": False}
    require(isinstance(lifecycle, dict) and set(lifecycle) == set(ints) | set(truth) |
            {"owner_bytes", "qualification_stream_bytes"}, "typed bridge lifecycle exact shape")
    require(all(type(lifecycle[k]) is int and lifecycle[k] == v for k, v in ints.items()) and
            all(lifecycle[k] is v for k, v in truth.items()), "typed bridge lifecycle exact counters/guards")
    require(type(lifecycle["owner_bytes"]) is int and 1024 <= lifecycle["owner_bytes"] <= 1152 and
            type(lifecycle["qualification_stream_bytes"]) is int and
            2592 <= lifecycle["qualification_stream_bytes"] <= 4096, "typed bridge host object size")
    return lifecycle


def parse_bridge_result(stdout):
    def unique(pairs):
        parsed = {}
        for key, value in pairs:
            require(key not in parsed, "duplicate bridge spectral receipt key")
            parsed[key] = value
        return parsed

    def bad_constant(value):
        raise Rejected("nonfinite JSON constant: " + value)

    body = json.loads(stdout, object_pairs_hook=unique, parse_constant=bad_constant)
    require(isinstance(body, dict) and "bridge_lifecycle" in body, "bridge metadata required")
    lifecycle = parse_lifecycle(body.pop("bridge_lifecycle"))
    core = parse_bridge_core(body)
    return core, lifecycle


def parse_bridge_core(body):
    # The retired-control parser requires its legacy canary field. It is not
    # part of the bridge's receipt: exact bridge-specific guards are checked
    # separately by parse_lifecycle. Adapt only the parser's input shape,
    # then remove the legacy-only flag; never persist or compare it as a
    # bridge observation.
    require(isinstance(body, dict) and "canaries" not in body, "legacy canary claim not permitted in bridge core")
    core = parse_result(json.dumps(dict(body, canaries=True), allow_nan=False), False)
    del core["canaries"]
    return core


def qualification(source, source_commit, dsp, out, cc_name, cxx_name):
    paths(source, dsp, out)
    require(platform.system() == "Linux" and platform.machine() == "x86_64", "Linux x86_64 host only")
    identity = verify_checkout(source, source_commit)
    vendor = vendor_identity(dsp)
    headers = pinned_headers(dsp)
    first = source_observations(source)
    vendor_files = {**vendor["selected_inputs"], **headers}
    env, steps = environment(), []
    with tempfile.TemporaryDirectory(prefix="luma-host-bridge-spectral-", dir=out.parent) as tmp:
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
               "-I", str(source / CONTRACTS), "-I", str(source / AUDIO)]
        # Use a canonical include directory: the audited depfile rejects
        # lexical parent traversals even when they would resolve correctly.
        inc += ["-I", str(source / "firmware/main"),
                "-I", str(source / "qualification/esp-dsp")]
        units = (
            ("ansi", cc, dsp / ANSI, ["-std=gnu11", "-D_esp_dsp_H_"],
             ["vendor/" + ANSI, "vendor/modules/common/include/dsp_tests.h", "vendor/modules/common/include/dsp_types.h",
              "vendor/modules/fft/include/dsps_fft2r.h", "shim/sdkconfig.h", "shim/esp_idf_version.h", "shim/esp_attr.h"]),
            ("common", cxx, dsp / COMMON, ["-std=c++20", "-fno-exceptions", "-fno-rtti"],
             ["vendor/" + COMMON, "vendor/modules/common/include/dsp_common.h"]),
            ("harness", cxx, source / HARNESS, ["-std=c++20", "-fno-exceptions", "-fno-rtti"],
             ["source/" + p for p in (HARNESS, *HEADERS, OWNER_HEADER, BRIDGE_HEADER)] + ["vendor/modules/fft/include/dsps_fft2r.h"]),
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
        executable = work / "host_bridge_spectral_parity_not_product"
        run([cxx, *BASE, "-no-pie", "-Wl,--gc-sections", *objects, "-lm", "-o", executable], work, env, steps)
        outputs[executable.name] = sha(executable.read_bytes())
        stdout, stderr = run([executable], work, env, steps, timeout=120)
        require(not stderr, "unexpected spectral execution stderr (including sanitizer findings)")
        body, lifecycle = parse_bridge_result(stdout)
        require(verify_checkout(source, identity["commit"]) == identity and source_observations(source) == first and
                vendor_identity(dsp) == vendor and pinned_headers(dsp) == headers, "input identity changed during research")
        report = {"schema": 1, "kind": BRIDGE_KIND, "status": "PASS", "source_checkout": identity, "dsp_checkout": vendor,
                  "first_party_inputs": first, "vendor_headers": headers, "checkout_unchanged": True,
                  "host": {"system": platform.system(), "machine": platform.machine(), "python": platform.python_version(),
                           "c": c_id, "cxx": cxx_id},
                  "host_shim_sha256": {name: sha(value) for name, value in SHIMS.items()},
                  "unused_vendor_test_umbrella_guard": "_esp_dsp_H_ defined only on ANSI C",
                  "non_system_compiler_dependencies": dependencies, "steps": steps,
                  "non_system_dependency_occurrences": dependency_occurrences, "outputs_sha256": outputs,
                  "harness_result": body, "bridge_lifecycle": lifecycle, "actual_backend_execution": BRIDGE_MODE, "sanitizers": ["address", "undefined"],
                  "leak_detection_enabled": True, "physical": "NOT_RUN", "hardware_performance": "NOT_RUN", "ae32_execution": "NOT_RUN",
                  "product_composition": "NOT_RUN", "license_release_approval": "NOT_RUN", "sdk_config_native_abi": "NOT_RUN",
                  "flash_authorized": False, "network_used": False,
                  "limitations": ["Synthetic 12-vector real-input test; 8 admitted after preprocessor, 4 explicitly rejected without vendor execution.",
                                  "No full-Q15/noise/general overflow, OOM, native ABI or AE32 proof; do not select this host-only adapter for production.",
                                  "Uses the existing 5 LSB and max(200000 Q30, 2%) numerical gates; not the prior 24 LSB complex research limit.",
                                  "Scope limited to first-party N512/H256 window and energy contracts plus actual pinned ANSI host transform.",
                                  "Synthetic energy aggregates and output digest only, no captured PCM or credentials; system toolchain is host TCB."]}
        report["limitations"].extend([
            "Explicit token and one resident flat workspace; the canonical typed workspace is field-marshalled, not reinterpreted.",
            "Canaries surround typed workspaces and the complete bridge object; not the bridge's private scalar array or embedded owner table independently.",
            "Qualification-only StreamWindow/spectrum composition, not an instance of the product-facing SpectralWindow template; no product default or envelope change.",
            "Idle scratch zero checks are ordinary C++ object observations, not a physical-memory scrubbing claim."])
        raw = (json.dumps(report, indent=2, sort_keys=True, allow_nan=False) + "\n").encode("utf-8")
        staging = work / "receipt.json"
        staging.write_bytes(raw)
        os.link(staging, out)
    print("ESP-DSP host ANSI through explicit typed bridge spectral research PASS (no ESP32 or product execution)")



def compare_receipts(direct, owned, bridge):
    control = compare_controls(direct, owned)
    require(isinstance(bridge, dict) and type(bridge.get("schema")) is int and bridge.get("schema") == 1 and
            bridge.get("kind") == BRIDGE_KIND and bridge.get("status") == "PASS" and
            bridge.get("actual_backend_execution") == BRIDGE_MODE and
            bridge.get("checkout_unchanged") is True and
            bridge.get("sanitizers") == ["address", "undefined"] and
            bridge.get("leak_detection_enabled") is True and
            bridge.get("physical") == bridge.get("ae32_execution") ==
            bridge.get("product_composition") == bridge.get("hardware_performance") ==
            bridge.get("sdk_config_native_abi") == "NOT_RUN" and
            bridge.get("flash_authorized") is False and bridge.get("network_used") is False,
            "invalid typed bridge scope")
    keys = ("source_checkout", "dsp_checkout", "host", "vendor_headers", "host_shim_sha256")
    require(all(bridge.get(k) == direct.get(k) for k in keys), "typed bridge/control identity differs")
    # Both old receipts must retain their original exact first-party identities;
    # the bridge has exactly the original closure plus its three new inputs.
    old_inputs = direct["first_party_inputs"]
    bridge_inputs = bridge.get("first_party_inputs")
    require(isinstance(old_inputs, dict) and set(old_inputs) == set(CONTROL_FIRST) and
            isinstance(bridge_inputs, dict) and set(bridge_inputs) == set(FIRST) and
            all(bridge_inputs[k] == old_inputs[k] for k in CONTROL_FIRST), "typed bridge input closure differs")
    for name, item in bridge_inputs.items():
        require(isinstance(item, dict) and set(item) == {"git_blob", "sha256"} and
                isinstance(item["git_blob"], str) and re.fullmatch(r"[0-9a-f]{40}", item["git_blob"]) and
                isinstance(item["sha256"], str) and re.fullmatch(r"[0-9a-f]{64}", item["sha256"]),
                "malformed first-party identity: " + name)
    before = parse_result(json.dumps(direct.get("harness_result"), allow_nan=False), False)
    del before["canaries"]  # legacy raw-workspace guard is not a numerical field
    after = parse_bridge_core(bridge.get("harness_result"))
    lifecycle = parse_lifecycle(bridge.get("bridge_lifecycle"))
    require(before == after, "direct/bridge spectral result differs")
    require(lifecycle["owner_bytes"] == control["owner_lifecycle"]["owner_bytes"],
            "owner object layout differs between control and bridge")
    # Compare all admitted digests and every common vector/aggregate field.
    return {"schema": 1, "kind": "esp-dsp-host-direct-owned-typed-bridge-spectral-comparison",
            "status": "PASS", "source_checkout": direct["source_checkout"],
            "dsp_checkout": direct["dsp_checkout"], "host": direct["host"],
            "full_common_numeric_harness_result_equal_all_three_modes": True,
            "admitted": control["admitted"], "rejected": control["rejected"],
            "compared_bins": control["compared_bins"],
            "vendor_calls_per_mode": control["vendor_calls_per_mode"],
            "admitted_vector_digests": control["admitted_vector_digests"],
            "max_error_lsb": control["max_error_lsb"],
            "owner_lifecycle": control["owner_lifecycle"], "bridge_lifecycle": lifecycle,
            "bridge_extra_inputs": {k: bridge_inputs[k] for k in EXTRA_FIRST},
            "physical": "NOT_RUN", "ae32_execution": "NOT_RUN",
            "product_composition": "NOT_RUN", "flash_authorized": False}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    q = sub.add_parser("qualify")
    q.add_argument("--source-root", required=True, type=Path)
    q.add_argument("--source-commit", required=True)
    q.add_argument("--esp-dsp", required=True, type=Path)
    q.add_argument("--output", required=True, type=Path)
    q.add_argument("--cc", default="gcc")
    q.add_argument("--cxx", default="g++")
    c = sub.add_parser("compare")
    c.add_argument("--direct", required=True, type=Path)
    c.add_argument("--owned", required=True, type=Path)
    c.add_argument("--bridge", required=True, type=Path)
    c.add_argument("--output", required=True, type=Path)
    args = p.parse_args()
    try:
        require(args.output.is_absolute() and not args.output.is_symlink(), "absolute non-symlink output required")
        if args.command == "qualify":
            qualification(args.source_root.resolve(strict=True), args.source_commit,
                          args.esp_dsp.resolve(strict=True), args.output.resolve(), args.cc, args.cxx)
        else:
            direct, direct_hash = load_receipt(args.direct)
            owned, owned_hash = load_receipt(args.owned)
            bridge, bridge_hash = load_receipt(args.bridge)
            result = compare_receipts(direct, owned, bridge)
            result["receipt_sha256"] = {"direct": direct_hash, "owned": owned_hash, "bridge": bridge_hash}
            with args.output.open("x", encoding="utf-8", newline="\n") as stream:
                json.dump(result, stream, indent=2, sort_keys=True, allow_nan=False)
                stream.write("\n")
            print("ESP-DSP direct vs owned vs typed bridge actual ANSI parity PASS (full common receipt)")
    except (OSError, ValueError, Rejected, subprocess.SubprocessError) as exc:
        print("ESP-DSP host ANSI typed bridge spectral research rejected:", exc, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
