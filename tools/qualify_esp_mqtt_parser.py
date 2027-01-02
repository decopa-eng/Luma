#!/usr/bin/env python3
"""Pinned complete-TU, non-networked MQTT 3.1.1 inbound helper qualification.

No ESP-IDF runtime, native callback, socket, broker, device, flash or product
activation. A rejected-oracle numeric helper result is an unchecked direct
helper observation, never proof of network acceptance or exploitable behavior.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
MQTT_COMMIT = "2c3e1e0942afcc5b3cea2710ffe220fe699da02a"
MQTT_TREE = "f3b5a05eccfc42412d055f7afed8c02859565918"
PROJECT = "qualification/esp-mqtt-parser"
OVERLAY = PROJECT + "/fixed_header_overlay.c.inc"
OVERLAY_MODE = "fixed-header-return-zero"
PUBLISH_OVERLAY_MODE = "fixed-header-and-publish-windows"
PUBLISH_WINDOW_OVERLAY = PROJECT + "/publish_window_overlay.c.inc"
PUBLISH_ID_OVERLAY = PROJECT + "/publish_id_overlay.c.inc"
VENDOR_BLOBS = {
    "lib/mqtt_msg.c": "582fc92d80b1229b910851b728cbcf2ec72345c3",
    "lib/include/mqtt_msg.h": "f09590dc976147bbdf55c383422cb7489bc50bf2",
    "lib/include/mqtt_config.h": "d96e2ad41d6ff64fc6e793fd72b900c513be7236",
    "lib/include/platform.h": "b3358b9fe06dba106128e64f6af5645fe92e363f",
    "lib/include/platform_esp32_idf.h": "98f5fe14f93a4c8f727197101345365b008fdda2",
    "include/mqtt_client.h": "4627585bcd8054df8df9121161a20bfc5ea0154e",
    "mqtt_client.c": "dd0ca7f2146b3345471c769391943aa86551a4a2",
    "Kconfig": "d438858b9e7177a00a33540553f285f43d4e832e",
    "LICENSE": "a623b53ffcbf30742ce5b393d500f0a83e6f642c",
}
FIRST_PARTY = (
    "tools/qualify_esp_mqtt_parser.py",
    "tests/qualification/test_esp_mqtt_parser_qualification.py",
    PROJECT + "/README.md",
    OVERLAY,
    PUBLISH_WINDOW_OVERLAY,
    PUBLISH_ID_OVERLAY,
    PROJECT + "/parser_conformance.c",
    PROJECT + "/host_declarations.h",
    PROJECT + "/shims/esp_err.h",
    PROJECT + "/shims/esp_event.h",
    PROJECT + "/shims/esp_transport.h",
    PROJECT + "/shims/sdkconfig.h",
)
VALID_HEADERS = {
    "header-zero": 0, "header-127": 127, "header-128": 128,
    "header-budget": 1024, "header-policy-limit": 1025,
    "header-16383": 16383, "header-16384": 16384,
    "header-2097151": 2097151, "header-2097152": 2097152,
    "header-protocol-max": 268435455,
}
REJECT_HEADERS = {
    "header-incomplete-empty": "incomplete",
    "header-incomplete-group": "incomplete",
    "header-noncanonical": "noncanonical",
    "header-over-width": "over_width",
}
REJECT_EXTENTS = {"header-incomplete-empty": 1, "header-incomplete-group": 2,
                  "header-noncanonical": 3, "header-over-width": 6}
WINDOW_CASES = {
    "publish-qos0": ("publish", ("topic_extent_ok", "payload_extent_ok", "header_complete", "id_ok")),
    "publish-qos1": ("publish", ("topic_extent_ok", "payload_extent_ok", "header_complete", "id_ok")),
    "publish-empty": ("publish", ("topic_extent_ok", "payload_extent_ok", "header_complete", "id_ok")),
    "publish-partial-prefix": ("publish", ("topic_extent_ok", "payload_extent_ok", "header_complete", "id_ok")),
    **{name: ("suback", ("extent_ok", "return_code_ok", "id_ok")) for name in
       ("suback-grant-0", "suback-grant-1", "suback-grant-2", "suback-denied")},
}
CASES = (*VALID_HEADERS, *REJECT_HEADERS, *WINDOW_CASES)
# Only the explicit publish-windows candidate expands the 22-case inventory.
PUBLISH_CONTROL_CASES = (
    "publish-window-qos2", "publish-window-qos1-empty",
    "publish-window-no-payload-yet", "publish-window-multibyte-remaining",
    "publish-window-declared-bound", "publish-window-null-output",
)
PUBLISH_REJECT_CASES = (
    "publish-window-reject-empty-input", "publish-window-reject-null-input",
    "publish-window-reject-incomplete-fixed", "publish-window-reject-noncanonical",
    "publish-window-reject-overwidth", "publish-window-reject-topic-length-short",
    "publish-window-reject-topic-empty", "publish-window-reject-topic-received-short",
    "publish-window-reject-topic-declared-short", "publish-window-reject-topic-wide-prefix",
    "publish-window-reject-id-received-short", "publish-window-reject-id-declared-short",
    "publish-window-reject-id-zero", "publish-window-reject-qos-reserved",
    "publish-window-reject-qos0-dup", "publish-window-reject-nonpublish",
)
PUBLISH_CASES = (*CASES, *PUBLISH_CONTROL_CASES, *PUBLISH_REJECT_CASES)
TEST_BODY_BUDGET = 1024  # explicit fixture-only policy, NOT a Luma production budget
SANITIZER_ENV = {
    "ASAN_OPTIONS": "detect_leaks=1:halt_on_error=1:abort_on_error=1",
    "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1",
}


class Rejected(ValueError):
    pass


def require(condition, message):
    if not condition:
        raise Rejected(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def blob(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()


def read(root, relative, limit=4 * 1024 * 1024):
    path = root / relative
    require(path.resolve(strict=True).is_relative_to(root) and not path.is_symlink() and
            path.is_file() and 0 <= path.stat().st_size <= limit, "invalid input: " + relative)
    return path.read_bytes()


def git(root, *args):
    result = subprocess.run(["git", "-C", str(root), *args], check=True, capture_output=True,
                            env=dict(os.environ, GIT_OPTIONAL_LOCKS="0"),
                            timeout=60, text=True, encoding="utf-8")
    return result.stdout.strip()


def checkout(root, expected_commit, pinned_tree=None):
    require(re.fullmatch("[0-9a-f]{40}", expected_commit), "full commit required")
    require(git(root, "rev-parse", "--show-toplevel") == root.as_posix(), "repository root mismatch")
    commit, tree = git(root, "rev-parse", "HEAD"), git(root, "rev-parse", "HEAD^{tree}")
    require(commit == expected_commit and (pinned_tree is None or tree == pinned_tree), "commit/tree mismatch")
    status_args = ["status", "--porcelain", "--untracked-files=all"]
    if pinned_tree:
        status_args.append("--ignored")
    require(not git(root, *status_args), "checkout changed or untracked")
    require(not git(root, "submodule", "status", "--recursive"), "unexpected submodule in selected checkout")
    return {"commit": commit, "tree": tree}


def identities(root, mqtt, source_commit):
    project = checkout(root, source_commit)
    vendor = checkout(mqtt, MQTT_COMMIT, MQTT_TREE)
    first, pinned = {}, {}
    for path in FIRST_PARTY:
        raw = read(root, path)
        expected = git(root, "rev-parse", "HEAD:" + path)
        require(blob(raw) == expected, "first-party blob mismatch: " + path)
        first[path] = {"git_blob": expected, "sha256": digest(raw), "bytes": len(raw)}
    for path, expected in VENDOR_BLOBS.items():
        raw = read(mqtt, path)
        require(git(mqtt, "rev-parse", "HEAD:" + path) == expected == blob(raw),
                "pinned ESP-MQTT blob mismatch: " + path)
        pinned[path] = {"git_blob": expected, "sha256": digest(raw), "bytes": len(raw)}
    return {"source_checkout": project, "mqtt_checkout": vendor,
            "first_party_inputs": first, "selected_vendor_inputs": pinned}


def run(args, *, cwd, evidence, label, timeout, env):
    argv = [str(x) for x in args]
    timed_out = False
    try:
        result = subprocess.run(argv, cwd=cwd, env=env, timeout=timeout, capture_output=True)
        code, stdout, stderr = result.returncode, result.stdout, result.stderr
    except subprocess.TimeoutExpired as exc:
        timed_out, code = True, None
        stdout, stderr = exc.stdout or b"", exc.stderr or b""
    # Fixed bounded fixture and compiler invocations; preserve exact logs,
    # fail closed rather than truncate. No live transport or external runner.
    require(len(stdout) <= 4 * 1024 * 1024 and len(stderr) <= 4 * 1024 * 1024,
            "evidence log exceeded fixture limit: " + label)
    for suffix, data in (("stdout.log", stdout), ("stderr.log", stderr)):
        (evidence / (label + "." + suffix)).write_bytes(data)
    return {"argv": argv, "exit_code": code, "timed_out": timed_out,
            "stdout_sha256": digest(stdout), "stderr_sha256": digest(stderr),
            "stdout_bytes": len(stdout), "stderr_bytes": len(stderr)}, stdout, stderr


def compile_width(value):
    width = 1
    while value >= 128:
        width += 1
        value //= 128
    return width + 1  # fixed type/flags byte


def parse_records(stdout):
    try:
        records = [json.loads(line) for line in stdout.decode("utf-8").splitlines() if line.strip()]
        return records if all(isinstance(x, dict) for x in records) else []
    except (UnicodeError, json.JSONDecodeError):
        return []


def sanitizer_observed(stderr):
    return bool(re.search(rb"(AddressSanitizer|UndefinedBehaviorSanitizer|LeakSanitizer|runtime error:)", stderr))


def classify(name, command, stdout, stderr, *, overlay=False, publish_overlay=False):
    records = parse_records(stdout)
    sanitizer = sanitizer_observed(stderr)
    base = {"case": name, "oracle_case": ("reject" if name in REJECT_HEADERS or name in PUBLISH_REJECT_CASES else "control"),
            **command, "sanitizer_diagnostic": sanitizer, "records": records}
    valid_oracle = False
    first = records[0] if records else {}
    if name in REJECT_HEADERS:
        valid_oracle = (first.get("kind") == "header" and first.get("case") == name and
                        first.get("oracle") == REJECT_HEADERS[name] and first.get("policy") == "reject" and
                        first.get("fixed") == 0 and first.get("remaining") == 0 and
                        first.get("extent") == REJECT_EXTENTS[name])
    if command.get("timed_out"):
        return {**base, "status": "FAIL", "disposition": "TIMEOUT"}
    if sanitizer:
        # Preserve raw log and nonzero status; never normalize an observed
        # sanitizer finding to PASS even if the independent oracle rejected.
        return {**base, "status": "FAIL",
                "disposition": "ORACLE_REJECT_SANITIZER_DIAGNOSTIC" if valid_oracle else "SANITIZER_DIAGNOSTIC"}
    if command.get("exit_code") != 0:
        return {**base, "status": "FAIL", "disposition": "PROCESS_FAILURE"}
    if name in PUBLISH_CONTROL_CASES or name in PUBLISH_REJECT_CASES:
        if not publish_overlay or not overlay:
            return {**base, "status": "FAIL", "disposition": "PUBLISH_SCOPE_NOT_SELECTED"}
        rejected = name in PUBLISH_REJECT_CASES
        expected_kind = "publish_reject" if rejected else "publish_window"
        fields = (("oracle_reject", "topic_rejected", "payload_rejected", "header_rejected", "id_rejected")
                  if rejected else
                  ("oracle_valid", "topic_extent_ok", "payload_extent_ok",
                   "header_complete", "id_ok", "null_guards"))
        valid = (len(records) == 1 and first.get("kind") == expected_kind and
                 first.get("case") == name and all(first.get(field) is True for field in fields))
        return {**base, "status": "PASS" if valid else "FAIL",
                "disposition": ("ORACLE_REJECT_EXACT_PUBLISH_SENTINELS" if rejected else
                                "PUBLISH_WINDOW_MATCH") if valid else "PUBLISH_ORACLE_MISMATCH"}
    if name in REJECT_HEADERS:
        if valid_oracle and len(records) == 2:
            vendor = records[1]
            if (vendor.get("kind") == "vendor_header" and vendor.get("case") == name and
                    type(vendor.get("numeric_total")) is int and type(vendor.get("fixed")) is int and
                    vendor.get("canonical_match") is False):
                if overlay and vendor["numeric_total"] == 0 and vendor["fixed"] == 0:
                    return {**base, "status": "PASS", "disposition": "ORACLE_REJECT_EXPLICIT_ZERO_SENTINEL"}
                return {**base, "status": "FAIL", "disposition": "ORACLE_REJECT_UNVALIDATED_NUMERIC"}
        return {**base, "status": "FAIL", "disposition": "ORACLE_OR_OBSERVATION_INVALID"}
    if name in VALID_HEADERS:
        value = VALID_HEADERS[name]
        fixed = compile_width(value)
        policy = "admit" if value <= TEST_BODY_BUDGET else "reject"
        valid = (len(records) == 2 and first.get("kind") == "header" and
                 first.get("case") == name and first.get("oracle") == "canonical" and
                 first.get("policy") == policy and first.get("fixed") == fixed and
                 first.get("extent") == fixed and first.get("remaining") == value)
        if valid:
            vendor = records[1]
            valid = (vendor.get("case") == name and vendor.get("kind") == "vendor_header" and
                     vendor.get("numeric_total") == fixed + value and vendor.get("fixed") == fixed and
                     vendor.get("canonical_match") is True)
        disposition = "CONTROL_MATCH" if policy == "admit" else "POLICY_REJECT_CANONICAL_MATCH"
    else:
        kind, fields = WINDOW_CASES[name]
        valid = (len(records) == 1 and first.get("case") == name and first.get("kind") == kind and
                 all(first.get(field) is True for field in fields))
        disposition = "WINDOW_CONTROL_MATCH"
    return {**base, "status": "PASS" if valid else "FAIL",
            "disposition": disposition if valid else "CONTROL_MISMATCH"}


def separate(a, b):
    return not a.is_relative_to(b) and not b.is_relative_to(a)


def make_overlay(original, replacement):
    # The entire original translation unit is pinned, checked before any edit.
    require(blob(original) == VENDOR_BLOBS["lib/mqtt_msg.c"], "overlay original blob mismatch")
    marker = b"size_t mqtt_get_total_length(const uint8_t *buffer, size_t length, int *fixed_size_len)"
    boundary = b"bool mqtt_header_complete(uint8_t *buffer, size_t buffer_length)"
    require(original.count(marker) == 1 and original.count(boundary) == 1 and
            replacement.count(marker) == 1 and boundary not in replacement and replacement.endswith(b"\n"),
            "overlay unique function extent")
    start, end = original.index(marker), original.index(boundary)
    require(start < end, "overlay function boundary order")
    return original[:start] + replacement + b"\n" + original[end:]


def make_publish_overlay(original, fixed, windows, publish_id):
    # Start from the independently qualified fixed-header replacement, with
    # full original blob verification in make_overlay. Then replace only the
    # two unique, ordered bounded source ranges. No fuzzy patch or vendor edit.
    source = make_overlay(original, fixed)
    header_marker = b"bool mqtt_header_complete(uint8_t *buffer, size_t buffer_length)"
    topic_marker = b"char *mqtt_get_publish_topic(uint8_t *buffer, size_t *length)"
    data_marker = b"char *mqtt_get_publish_data(uint8_t *buffer, size_t *length)"
    suback_boundary = b"char *mqtt_get_suback_data(uint8_t *buffer, size_t *length)"
    id_marker = b"uint16_t mqtt_get_id(uint8_t *buffer, size_t length)"
    id_boundary = (b"    case MQTT_MSG_TYPE_PUBACK:\n"
                   b"    case MQTT_MSG_TYPE_PUBREC:\n"
                   b"    case MQTT_MSG_TYPE_PUBREL:")
    require(all(source.count(x) == 1 for x in
                (header_marker, topic_marker, data_marker, suback_boundary, id_marker, id_boundary)),
            "publish overlay original unique function extent")
    require(all(windows.count(x) == 1 for x in (header_marker, topic_marker, data_marker)) and
            all(x not in windows for x in (suback_boundary, id_marker, id_boundary)) and
            windows.endswith(b"\n") and publish_id.count(id_marker) == 1 and
            id_boundary not in publish_id and publish_id.endswith(b"\n"),
            "publish overlay replacement extent invalid")
    h, t, d, sa, ident, end = (source.index(x) for x in
                                 (header_marker, topic_marker, data_marker, suback_boundary,
                                  id_marker, id_boundary))
    require(h < t < d < sa < ident < end, "publish overlay bounded order")
    # Explicitly keep non-PUBLISH id branches and suback helper byte-for-byte.
    return source[:h] + windows + b"\n" + source[sa:ident] + publish_id + source[end:]


def report_write(out, report):
    (out / "receipt.json").write_text(json.dumps(report, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    files = [x for x in sorted(out.iterdir()) if x.is_file() and x.name != "SHA256SUMS"]
    (out / "SHA256SUMS").write_text("".join(digest(x.read_bytes()) + "  " + x.name + "\n" for x in files), encoding="utf-8")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--esp-mqtt", required=True, type=Path)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--candidate-overlay", choices=(OVERLAY_MODE, PUBLISH_OVERLAY_MODE), default=None,
                        help="explicit isolated helper-only candidate; never product adoption")
    args = parser.parse_args(argv)
    out = None
    overlay_selected = args.candidate_overlay is not None
    publish_selected = args.candidate_overlay == PUBLISH_OVERLAY_MODE
    case_names = PUBLISH_CASES if publish_selected else CASES
    report = {
        "schema": 1, "kind": "esp-mqtt-inbound-helper-host-qualification-only",
        "status": "FAIL", "scope": "DIRECT_HELPERS_ONLY", "compiler": None, "compile": {},
        "candidate_overlay": args.candidate_overlay, "native_receive_path_mitigation": "NOT QUALIFIED",
        "cases": [], "test_only_body_budget": TEST_BODY_BUDGET,
        "host_shims": "DECLARATION_ONLY_NOT_ESP_ABI", "runtime_sdk": "NOT RUN",
        "mqtt_client_receive_path": "NOT RUN", "native_callback_dispatch": "NOT RUN",
        "network_broker_device": "NOT RUN", "flash_authorized": False, "product_promotion": "NOT AUTHORIZED",
        "qualification_policy": ("canonical controls must match; candidate invalid header must return exact zero/zero "
                                 "sentinel; all unchecked results or sanitizer diagnostics FAIL" if overlay_selected else
                                 "canonical controls must match; any rejected-oracle unchecked numeric result or "
                                 "sanitizer diagnostic is FAIL, not vendor wire acceptance or exploit proof"),
    }
    if publish_selected:
        report["qualification_policy"] += "; PUBLISH window controls must match; rejected windows must return exact NULL/0/false/0"
    try:
        require(sys.platform == "linux", "Linux host sanitizer qualification required")
        require(args.output.is_absolute() and args.esp_mqtt.is_absolute() and args.compiler.is_absolute(),
                "absolute paths required")
        root, mqtt = ROOT.resolve(strict=True), args.esp_mqtt.resolve(strict=True)
        require(not os.path.lexists(args.output), "fresh output directory required")
        proposed = args.output.parent.resolve(strict=True) / args.output.name
        require(all(separate(a, b) for a, b in ((root, mqtt), (root, proposed), (mqtt, proposed))),
                "source/vendor/output must be separate")
        proposed.mkdir(exist_ok=False)
        out = proposed
        original = identities(root, mqtt, args.source_commit)
        report.update(original)
        compiler = args.compiler.resolve(strict=True)
        require(compiler.is_file() and os.access(compiler, os.X_OK), "compiler unavailable")
        require(compiler.stat().st_size <= 128 * 1024 * 1024, "compiler executable size invalid")
        nm = shutil.which("nm")
        require(nm is not None, "nm required")
        report["compiler"] = {"path": str(compiler), "sha256": digest(compiler.read_bytes()), "machine": platform.machine()}
        env = dict(os.environ, **SANITIZER_ENV, GIT_OPTIONAL_LOCKS="0", PYTHONDONTWRITEBYTECODE="1")
        report["sanitizer_environment"] = SANITIZER_ENV
        location = root / PROJECT
        with tempfile.TemporaryDirectory(prefix="luma-mqtt-helper-") as temporary:
            work = Path(temporary).resolve(strict=True)
            require(all(separate(work, p) for p in (root, mqtt, out)), "scratch directory not separate")
            command, version, _ = run([compiler, "--version"], cwd=work, evidence=out,
                                      label="compiler-version", timeout=30, env=env)
            require(command["exit_code"] == 0 and
                    re.search(rb"(gcc|GCC|clang|Clang|Free Software Foundation)", version), "expected GCC/Clang")
            report["compile"]["compiler_version"] = command
            common = [compiler, "-std=c11", "-O1", "-g", "-fsanitize=address,undefined",
                      "-fno-sanitize-recover=all", "-fno-omit-frame-pointer", "-fno-pie",
                      "-ffunction-sections", "-fdata-sections", "-Werror=implicit-function-declaration",
                      "-I", location / "shims", "-I", mqtt / "include", "-I", mqtt / "lib/include",
                      "-include", location / "host_declarations.h"]
            vendor_source = mqtt / "lib/mqtt_msg.c"
            if overlay_selected:
                baseline = read(mqtt, "lib/mqtt_msg.c")
                replacement = read(root, OVERLAY)
                candidate = make_overlay(baseline, replacement)
                if publish_selected:
                    window_replacement = read(root, PUBLISH_WINDOW_OVERLAY)
                    id_replacement = read(root, PUBLISH_ID_OVERLAY)
                    candidate = make_publish_overlay(baseline, replacement, window_replacement, id_replacement)
                vendor_source = work / "mqtt_msg_overlay.c"
                vendor_source.write_bytes(candidate)
                require(vendor_source.read_bytes() == candidate, "candidate TU transfer mismatch")
                report["overlay_identity"] = {"base_git_blob": blob(baseline), "base_sha256": digest(baseline),
                                              "replacement_sha256": digest(replacement),
                                              "candidate_sha256": digest(candidate), "candidate_bytes": len(candidate),
                                              "scope": "ONE_FUNCTION_ONLY; SOURCE CHECKOUTS UNCHANGED"}
                if publish_selected:
                    report["overlay_identity"].update({
                        "publish_window_sha256": digest(window_replacement),
                        "publish_id_sha256": digest(id_replacement),
                        "scope": "FIXED_LENGTH_AND_DIRECT_PUBLISH_WINDOWS; NON_PUBLISH_ID_BRANCHES_AND_SOURCE_CHECKOUTS_UNCHANGED",
                    })
            for label, source, obj in (("vendor-compile", vendor_source, work / "vendor.o"),
                                       ("fixture-compile", location / "parser_conformance.c", work / "fixture.o")):
                command, _, _ = run([*common, "-c", source, "-o", obj], cwd=work, evidence=out,
                                    label=label, timeout=90, env=env)
                report["compile"][label] = command
                require(command["exit_code"] == 0 and obj.is_file(), label + " failed")
                report["compile"][label]["object_sha256"] = digest(obj.read_bytes())
            exe = work / "qualification"
            command, _, _ = run([compiler, "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                                  "-fno-pie", "-no-pie", "-Wl,--gc-sections", work / "fixture.o",
                                  work / "vendor.o", "-o", exe], cwd=work, evidence=out, label="link",
                                timeout=90, env=env)
            report["compile"]["link"] = command
            require(command["exit_code"] == 0 and exe.is_file(), "whole-TU host link failed")
            report["compile"]["link"]["executable_sha256"] = digest(exe.read_bytes())
            # Check linked binary does not depend on shim/vendor outbound,
            # transport or native SDK symbols. No fake platform_random definition.
            command, symbols, _ = run([nm, "-u", exe], cwd=work, evidence=out, label="undefined-symbols",
                                       timeout=30, env=env)
            report["compile"]["undefined_symbols"] = command
            require(command["exit_code"] == 0, "undefined symbol inspection failed")
            undefined = [row.split()[-1].split("@")[0] for row in symbols.decode("utf-8").splitlines() if row.strip()]
            report["undefined_symbol_names"] = undefined
            require(not any(x.startswith(("esp_", "platform_", "xTask", "vTask")) or
                            x in {"socket", "connect", "send", "recv", "bind", "listen", "accept", "getaddrinfo"}
                            for x in undefined), "network/native dependency in host executable")
            for name in case_names:
                command, stdout, stderr = run([exe, name], cwd=work, evidence=out, label=name, timeout=10, env=env)
                report["cases"].append(classify(name, command, stdout, stderr, overlay=overlay_selected,
                                                publish_overlay=publish_selected))
            if overlay_selected:
                require(vendor_source.read_bytes() == candidate, "overlay source changed during qualification")
        require(identities(root, mqtt, args.source_commit) == original, "checkout changed during qualification")
        report["source_unchanged"] = True
        report["summary"] = {
            "total": len(case_names), "observed": len(report["cases"]),
            "pass": sum(row["status"] == "PASS" for row in report["cases"]),
            "fail": sum(row["status"] != "PASS" for row in report["cases"]),
            "control_cases": len(VALID_HEADERS) + len(WINDOW_CASES) + (len(PUBLISH_CONTROL_CASES) if publish_selected else 0),
            "rejected_oracle_cases": len(REJECT_HEADERS) + (len(PUBLISH_REJECT_CASES) if publish_selected else 0),
            "control_pass": sum(row["status"] == "PASS" and row["oracle_case"] == "control" for row in report["cases"]),
            "sanitizer_diagnostics": sum(row["sanitizer_diagnostic"] for row in report["cases"]),
        }
        if report["summary"]["fail"] == 0:
            report["status"] = "PASS"
    except (Rejected, OSError, subprocess.SubprocessError, ValueError) as error:
        report["error"] = str(error)
    finally:
        if out is not None:
            report_write(out, report)
    print(json.dumps({"status": report["status"], "summary": report.get("summary"), "error": report.get("error"),
                      "receipt": str(out / "receipt.json") if out else None, "native_runtime": "NOT RUN"}))
    return 0 if report["status"] == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())

