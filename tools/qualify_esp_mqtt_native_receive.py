#!/usr/bin/env python3
"""Isolated exact ESP-MQTT native receive overlay compile/link. NEVER execute or flash."""
import argparse
import json
import os
from pathlib import Path, PurePosixPath
import re
import shlex
import subprocess
import sys

sys.dont_write_bytecode = True
from build_qualification import CANDIDATE, ROOT, verify_checkout, git_text
from audit_qualification import (Rejected, require, read_local, sha, git_blob, strict_json,
                                 expand_sdk_response, verify_elf, verify_image, verify_partitions)
from qualify_esp_dsp import (NativeELF, separate, object_rel, map_member, pointer_witness,
                             MAX_DB, MAX_ARTIFACT, SDK_TREE)
from qualify_esp_mqtt_retirement import vendor_identity, check_config
from qualify_esp_mqtt_parser import make_publish_overlay, OVERLAY, PUBLISH_WINDOW_OVERLAY, PUBLISH_ID_OVERLAY

PROJECT_PATH = "qualification/esp-mqtt-native-receive"
PROJECT = "luma_esp_mqtt_native_receive_qualification_not_product"
ENTRY = PROJECT_PATH + "/main/mqtt_native_receive_entry.cpp"
PLANNER = "qualification/esp-mqtt-receive-prefix/"
CLIENT = "mqtt_client.c"
MSG = "lib/mqtt_msg.c"
START = "esp_mqtt_client_start"
PLANNER_APIS = ("luma_rx_plan_fixed_prefix", "luma_rx_plan_publish_topic_length",
                "luma_rx_commit_prefix_read")
PARSER_APIS = ("mqtt_get_total_length", "mqtt_header_complete", "mqtt_get_publish_topic",
               "mqtt_get_publish_data", "mqtt_get_id")
VENDOR_SOURCES = (CLIENT, MSG, "lib/mqtt_outbox.c", "lib/platform_esp32_idf.c", "mqtt_receive_prefix.c")
FIRST_PARTY = (
    ENTRY, PROJECT_PATH + "/CMakeLists.txt", PROJECT_PATH + "/main/CMakeLists.txt",
    PROJECT_PATH + "/sdkconfig.defaults", OVERLAY, PUBLISH_WINDOW_OVERLAY, PUBLISH_ID_OVERLAY,
    PROJECT_PATH + "/receive_client_overlay.c.inc", PROJECT_PATH + "/publish_delivery_overlay.c.inc",
    PROJECT_PATH + "/publish_process_overlay.c.inc", PLANNER + "mqtt_receive_prefix.c",
    PLANNER + "mqtt_receive_prefix.h", "tools/qualify_esp_mqtt_native_receive.py",
    "tools/qualify_esp_mqtt_retirement.py", "tools/qualify_esp_mqtt_parser.py",
    "tools/qualify_esp_dsp.py", "tools/audit_qualification.py", "tools/build_qualification.py",
    "docs/research/DUAL_PARTITIONS_CANDIDATE.csv",
    ".github/workflows/ev154-esp-mqtt-native-receive-link.yml",
)
REPLACEMENTS = (
    ("receive_client_overlay.c.inc",
     b"static int mqtt_message_receive(esp_mqtt_client_handle_t client, int read_poll_timeout_ms)\n{",
     b"\nstatic esp_err_t mqtt_process_receive(esp_mqtt_client_handle_t client)\n",
     "eecceb9fa52336ac90fa3c33d8e15287de230ced41ff2e8bf84c0020fbc9b837",
     "2bc22e6cab39369fcb136b504d89791e37d64219081d6af5de8f35050fc4ff30"),
    ("publish_delivery_overlay.c.inc",
     b"static esp_err_t deliver_publish(esp_mqtt_client_handle_t client)\n",
     b"\nstatic esp_err_t deliver_suback(esp_mqtt_client_handle_t client)\n",
     "f02447a492b9baa0f7061f79cefa1245a43a89e122d50b4206566e3c5e1fa69a",
     "f1975ad70e0bf4fd69a3cdf392e5dc8a85c860af71c1c06a6f33e61807bcf790"),
    ("publish_process_overlay.c.inc",
     b"    int read_len = client->mqtt_state.message_length;\n",
     b"    ESP_LOGD(TAG, \"msg_type=%d, msg_id=%d\", msg_type, msg_id);",
     "285d5126148bb08a588987b8fef64a60f72adf76108b68a55a0f7d9b4726e20c",
     "e27ff197b39e738d89087a3027a63c29d56bc9c0d2920884a5d9bf5d109ae896"),
)
PARSER_HASH = "43364e4459a0fcc021be3aa1e442b9006d02a015f74181193c43be537a45152d"
PLANNER_HASH = {"mqtt_receive_prefix.c": "6d59621bb836c5f168c2c2a6fd8d0b099b2a738444bd431c84426bdcc9d7c218",
                "mqtt_receive_prefix.h": "5c29f8da2cb67808f07cb462ecdd564fc28f2151bed75899afbc0663da48b573"}


def first_party(root):
    raw, result = {}, {}
    for rel in FIRST_PARTY:
        data = read_local(root, rel, 4*1024*1024)
        expected = git_text(root, "rev-parse", "HEAD:" + rel)
        require(git_blob(data) == expected, "first-party blob mismatch: " + rel)
        raw[rel] = data
        result[rel] = {"git_blob": expected, "sha256": sha(data), "bytes": len(data)}
    return raw, result


def tracked_files(mqtt):
    result = subprocess.run(["git", "-C", str(mqtt), "ls-tree", "-r", "-z", "HEAD"],
                            check=True, capture_output=True, timeout=60)
    require(result.stdout.endswith(b"\0") and len(result.stdout) <= 1024*1024,
            "MQTT tracked inventory rejected")
    files = {}
    for row in result.stdout[:-1].split(b"\0"):
        metadata, raw_name = row.split(b"\t", 1)
        mode, kind, blob = metadata.decode("ascii").split()
        name = raw_name.decode("utf-8")
        p = PurePosixPath(name)
        require(kind == "blob" and mode in ("100644", "100755") and name == p.as_posix()
                and not p.is_absolute() and not {"..", ".", ".git"}.intersection(p.parts)
                and name not in files and "\\" not in name,
                "non-regular MQTT tracked file: " + name)
        data = read_local(mqtt, name, 8*1024*1024, allow_empty=True)
        require(git_blob(data) == blob, "MQTT tracked blob mismatch: " + name)
        files[name] = (mode, data)
    require(files, "empty MQTT tracked inventory")
    return files


def inventory(files):
    return {name: {"git_blob": git_blob(data), "sha256": sha(data),
                   "bytes": len(data), "git_mode": mode}
            for name, (mode, data) in sorted(files.items())}


def materialize(root, files):
    root.mkdir(parents=True, exist_ok=False)
    for name, (mode, data) in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("xb") as f:
            f.write(data)
        path.chmod(0o755 if mode == "100755" else 0o644)


def verify_generated(root, files):
    actual = set()
    for path in root.rglob("*"):
        require(not path.is_symlink(), "generated MQTT symlink")
        if path.is_dir():
            continue
        require(path.is_file(), "generated MQTT non-regular file")
        actual.add(path.relative_to(root).as_posix())
    require(actual == set(files), "generated MQTT tracked file inventory changed")
    for name, (mode, data) in files.items():
        path = root / name
        require(read_local(root, name, 8*1024*1024, allow_empty=True) == data and
                bool(path.stat().st_mode & 0o111) == (mode == "100755"),
                "generated MQTT file changed: " + name)


def replace_range(source, start, end, input_sha, replacement, replacement_sha):
    require(source.count(start) == 1 and source.count(end) == 1,
            "MQTT original range anchor ambiguity")
    i, j = source.index(start), source.index(end)
    require(i < j and sha(source[i:j]) == input_sha and sha(replacement) == replacement_sha and
            replacement.endswith(b"\n") and end not in replacement,
            "MQTT range/replacement identity mismatch")
    return source[:i] + replacement + source[j:]


def generated_files(original, fp):
    result = dict(original)
    base = original[CLIENT][1]
    original_client = base
    # Each exact replacement has its own preimage hash. Earlier nonoverlapping
    # replacements may shift byte offsets; unique literal anchors remain exact.
    for name, start, end, input_sha, replacement_sha in REPLACEMENTS:
        base = replace_range(base, start, end, input_sha, fp[PROJECT_PATH+"/"+name], replacement_sha)
    result[CLIENT] = (original[CLIENT][0], base)
    parser = make_publish_overlay(original[MSG][1], fp[OVERLAY], fp[PUBLISH_WINDOW_OVERLAY], fp[PUBLISH_ID_OVERLAY])
    require(sha(parser) == PARSER_HASH, "EV153 parser candidate hash mismatch")
    result[MSG] = (original[MSG][0], parser)
    for name, digest in PLANNER_HASH.items():
        require(name not in original and sha(fp[PLANNER+name]) == digest, "EV152 planner identity")
        result[name] = ("100644", fp[PLANNER+name])
    cmake = original["CMakeLists.txt"][1]
    before = b"set(srcs mqtt_client.c lib/mqtt_msg.c lib/mqtt_outbox.c lib/platform_esp32_idf.c)"
    after = before[:-1] + b" mqtt_receive_prefix.c)"
    require(cmake.count(before) == 1, "original vendor source-list boundary")
    result["CMakeLists.txt"] = (original["CMakeLists.txt"][0], cmake.replace(before, after))
    changed = {name for name in original if original[name] != result[name]}
    require(changed == {CLIENT, MSG, "CMakeLists.txt"} and
            set(result)-set(original) == set(PLANNER_HASH), "unexpected generated modifications")
    return result, {"original_client_sha256": sha(original_client),
                    "generated_client_sha256": sha(base), "generated_parser_sha256": sha(parser),
                    "exact_range_replacements": [{"path": name, "preimage_sha256": old, "replacement_sha256": new}
                                                for name, _, _, old, new in REPLACEMENTS],
                    "changed_paths": sorted(changed), "added_paths": sorted(PLANNER_HASH)}

def compile_rows(raw, root, sdk, mqtt, original, build):
    expected = {root / ENTRY: "main",
                **{mqtt / rel: "esp-mqtt" for rel in VENDOR_SOURCES}}
    found, hashes, compilers = {}, {}, {}
    rows = strict_json(raw)
    require(isinstance(rows, list) and rows, "MQTT compile DB shape")
    cpp = None
    for row in rows:
        cwd = Path(row["directory"]).resolve(strict=True)
        src = (cwd / row["file"]).resolve(strict=True)
        if src.is_relative_to(root) or src.is_relative_to(mqtt):
            require(src in expected, "unexpected first-party or vendor MQTT TU: " + str(src))
        else:
            require(not src.is_relative_to(original), "original MQTT TU compiled instead of generated copy")
            require(src.is_relative_to(sdk) or src.is_relative_to(build), "unexpected MQTT external TU")
            continue
        require(src not in found and cwd == build, "duplicate MQTT source or wrong build directory")
        owner = expected[src]
        argv = row.get("arguments") or shlex.split(row["command"])
        require(isinstance(argv, list) and argv and all(isinstance(arg, str) for arg in argv), "MQTT argv")
        compiler = Path(argv[0])
        accepted = ("xtensa-esp32-elf-g++", "xtensa-esp32-elf-c++") if owner == "main" else ("xtensa-esp32-elf-gcc",)
        require(compiler.is_absolute() and compiler.name in accepted, "MQTT exact compiler identity")
        executable = compiler.resolve(strict=True)
        require(executable.is_file() and 0 < executable.stat().st_size <= 64 * 1024 * 1024,
                "MQTT compiler size")
        compilers[str(executable)] = sha(executable.read_bytes())
        if owner == "main":
            cpp = compiler
            argv = expand_sdk_response(argv, cwd, build, ("cxxflags",), hashes, "MQTT compile")
            standards = [arg for arg in argv if arg.startswith("-std=")]
            opts = [arg for arg in argv if re.fullmatch(r"-O(?:[0-9sgz]|fast)?", arg)]
            require(standards and standards[-1] == "-std=c++20" and opts and opts[-1] == "-Os" and
                    {"-fno-exceptions", "-fno-rtti", "-DLUMA_MQTT_NATIVE_RECEIVE_QUALIFICATION_ONLY=1"} <= set(argv) and
                    not {"-fexceptions", "-frtti", "-ffast-math", "-Ofast", "-flto", "-flto=auto"}.intersection(argv),
                    "MQTT first-party effective flags")
        require(argv.count("-c") == 1 and argv.index("-c") + 1 < len(argv) and
                (cwd / argv[argv.index("-c") + 1]).resolve(strict=True) == src, "MQTT source compile argument")
        rel = src.relative_to(root if owner == "main" else mqtt).as_posix()
        found[src] = {"source": rel, "source_sha256": sha(src.read_bytes()),
                      "object": object_rel(build, cwd, argv, src.name, owner)}
    require(set(found) == set(expected) and cpp is not None, "selected MQTT compile rows missing")
    result = subprocess.run([str(cpp), "-dumpfullversion"], check=True, capture_output=True, text=True, timeout=20)
    require(result.stdout.strip() == "15.2.0", "MQTT compiler version")
    return {"selected_rows": {v["source"]: v for v in found.values()}, "first_party_translation_units": 1,
            "vendor_compile_db_rows": len(VENDOR_SOURCES), "compiler_sha256": compilers,
            "response_sha256": hashes, "compiler": result.stdout.strip()}, cpp



def direct_relocations(elf, names):
    result = {}
    for name in names:
        indices = [i for i, s in enumerate(elf.symbols) if s.name == name and
                   s.binding == 1 and s.section == 0]
        require(len(indices) == 1, "native receive exact undefined API: " + name)
        rows = [{"section": elf.sections[r.section].name, "offset": r.offset, "type": r.kind}
                for r in elf.relocations if r.symbol == indices[0] and r.kind]
        require(rows, "native receive direct relocation absent: " + name)
        result[name] = rows
    return result


def dependencies(build, original, generated, obj, expected):
    r = subprocess.run(["ninja", "-C", str(build), "-t", "deps", obj],
                       check=True, capture_output=True, text=True, timeout=120)
    require(r.stdout and len(r.stdout) <= 1024*1024 and not r.stderr,
            "native receive Ninja dependency receipt")
    paths = [(build / row.strip()).resolve(strict=True) for row in r.stdout.splitlines()
             if row.startswith("    ")]
    require(all(not path.is_relative_to(original) for path in paths) and
            all(paths.count(generated/rel) == 1 for rel in expected),
            "original or missing generated dependency: " + obj)
    return {"count": len(paths), "ninja_deps_sha256": sha(r.stdout.encode("utf-8")),
            "exact_generated_headers": {rel: sha((generated/rel).read_bytes()) for rel in expected}}


def inspect_outputs(root, sdk, mqtt, original, build):
    items = ["compile_commands.json", "sdkconfig", PROJECT+".elf", PROJECT+".map",
             PROJECT+".bin", "partition_table/partition-table.bin"]
    raw = {p: read_local(build, p, MAX_DB if p == "compile_commands.json" else MAX_ARTIFACT)
           for p in items}
    low, high = check_config(raw["sdkconfig"])
    compile_info, cpp = compile_rows(raw["compile_commands.json"], root, sdk, mqtt, original, build)
    objects = {name: row["object"] for name, row in compile_info["selected_rows"].items()}
    for p in objects.values():
        raw[p] = read_local(build, p, MAX_ARTIFACT)
    entry, client, msg, planner = (NativeELF(raw[objects[k]], 1)
                                  for k in (ENTRY, CLIENT, MSG, "mqtt_receive_prefix.c"))
    linked = NativeELF(raw[PROJECT+".elf"], 2)
    map_text = raw[PROJECT+".map"].decode("utf-8")
    main = entry.function("app_main")
    require(set(entry.undefined_names()) == {START},
            "entry must retain only the start address; no other SDK direct references")
    entry_refs = pointer_witness(entry, main, (START,))
    client.function(START)
    direct = direct_relocations(client, PLANNER_APIS + PARSER_APIS)
    vendor_arch = "esp-idf/esp-mqtt/libesp-mqtt.a"
    maps = {"app_main": map_member(map_text, linked.function("app_main", True),
                                   "esp-idf/main/libmain.a", Path(ENTRY).name+".obj", build)}
    for name, unit, owner in ((START, client, CLIENT),
                              *((n, planner, "mqtt_receive_prefix.c") for n in PLANNER_APIS),
                              *((n, msg, MSG) for n in PARSER_APIS)):
        unit.function(name)
        maps[name] = map_member(map_text, linked.function(name, True),
                                vendor_arch, Path(owner).name+".obj", build)
    disasm = subprocess.run([str(cpp.parent/"xtensa-esp32-elf-objdump"), "-dr",
                             str(build/objects[ENTRY])], check=True, capture_output=True, timeout=120)
    require(0 < len(disasm.stdout) <= 1024*1024 and not disasm.stderr and
            not re.search(rb"\bcall(?:0|4|8|12|x0|x4|x8|x12)\b", disasm.stdout),
            "entry disassembly contains an SDK call or lacks evidence")
    deps = {name: dependencies(build, original, mqtt, objects[name], required)
            for name, required in (
                (ENTRY, ("include/mqtt_client.h",)),
                (CLIENT, ("include/mqtt_client.h", "lib/include/mqtt_msg.h", "mqtt_receive_prefix.h")),
                (MSG, ("lib/include/mqtt_msg.h",)),
                ("mqtt_receive_prefix.c", ("mqtt_receive_prefix.h",)),
            )}
    image = verify_image(raw[PROJECT+".bin"], "esp32", low, high,
                         verify_elf(raw[PROJECT+".elf"], "esp32"))
    part = verify_partitions(raw["partition_table/partition-table.bin"],
                            read_local(root, "docs/research/DUAL_PARTITIONS_CANDIDATE.csv", 1024*1024))
    require(all(read_local(build, p, MAX_DB if p == "compile_commands.json" else MAX_ARTIFACT) == data
                for p, data in raw.items()), "native receive build outputs changed during audit")
    return {"compile": compile_info, "linked_symbol_owners": maps,
            "entry_address_only_relocations": entry_refs, "entry_object_bytes": main.size,
            "entry_disassembly_sha256": sha(disasm.stdout), "entry_disassembly_bytes": len(disasm.stdout),
            "direct_generated_client_relocations": direct, "selected_dependencies": deps,
            "image": image, "partitions": part, "output_sha256": {p: sha(data) for p, data in raw.items()}}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--esp-mqtt", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args(argv)
    try:
        require(sys.platform == "linux" and args.output.is_absolute() and args.esp_mqtt.is_absolute(),
                "Linux absolute paths required")
        os.environ.update(GIT_OPTIONAL_LOCKS="0", PYTHONDONTWRITEBYTECODE="1")
        sdk_value = os.environ.get("IDF_PATH")
        require(sdk_value, "active verified SDK required")
        sdk, original = Path(sdk_value).resolve(strict=True), args.esp_mqtt.resolve(strict=True)
        require(original.name == "esp-mqtt" and original.is_dir() and sdk.is_dir() and
                separate(ROOT, sdk) and separate(ROOT, original) and separate(sdk, original),
                "separate pinned input checkouts")
        require(not os.path.lexists(args.output), "fresh output required")
        out = args.output.parent.resolve(strict=True)/args.output.name
        generated = out.parent/"esp-mqtt-native-overlay"/"esp-mqtt"
        require(out.name == "esp32" and not os.path.lexists(generated.parent) and
                all(separate(out, p) and separate(generated.parent, p) for p in (ROOT, sdk, original)) and
                separate(out, generated.parent), "separate fresh ESP32 build and generated component")
        source_id, sdk_id = verify_checkout(ROOT, args.source_commit), verify_checkout(sdk, CANDIDATE)
        require(sdk_id["tree"] == SDK_TREE, "SDK exact tree")
        mqtt_id = vendor_identity(original)
        fp, fp_id = first_party(ROOT)
        source_files = tracked_files(original)
        copied, derivation = generated_files(source_files, fp)
        materialize(generated, copied)
        verify_generated(generated, copied)
        out.mkdir(exist_ok=False)
        command = [sys.executable, str(sdk/"tools/idf.py"), "-G", "Ninja",
                   "-C", str(ROOT/PROJECT_PATH), "-B", str(out),
                   "-DLUMA_BUILD_MODE=esp-mqtt-native-receive-qualification", "-DIDF_TARGET=esp32",
                   "-DLUMA_ESP_MQTT_SOURCE="+str(generated), "-DSDKCONFIG="+str(out/"sdkconfig"), "build"]
        print(command, flush=True)
        r = subprocess.run(command, check=False, env=dict(os.environ, IDF_COMPONENT_MANAGER="0",
                                                          PYTHONDONTWRITEBYTECODE="1"))
        if r.returncode:
            return r.returncode
        audited = inspect_outputs(ROOT, sdk, generated, original, out)
        verify_generated(generated, copied)
        require(verify_checkout(ROOT, args.source_commit) == source_id and
                verify_checkout(sdk, CANDIDATE) == sdk_id and vendor_identity(original) == mqtt_id and
                tracked_files(original) == source_files and first_party(ROOT)[1] == fp_id,
                "original pinned inputs changed")
        receipt = {"schema": 1, "kind": "esp-mqtt-native-receive-overlay-compile-link-only",
                   "status": "PASS", "target": "esp32", "source_checkout": source_id,
                   "sdk_checkout": sdk_id, "mqtt_checkout": mqtt_id, "first_party_inputs": fp_id,
                   "original_tracked_files": inventory(source_files), "generated_files": inventory(copied),
                   "overlay_derivation": derivation, **audited, "original_inputs_unchanged": True,
                   "generated_inputs_unchanged_during_build": True, "managed_component_manager": "disabled",
                   "native_receive_execution": "NOT RUN", "transport": "NOT RUN",
                   "worker_or_callback": "NOT RUN", "protocol_conformance": "NOT QUALIFIED",
                   "physical": "NOT RUN", "network": "NOT RUN", "product": "NOT RUN",
                   "flash_authorized": False}
        path = out/"esp_mqtt_native_receive_qualification.json"
        with path.open("x", encoding="utf-8") as f:
            json.dump(receipt, f, sort_keys=True, indent=2); f.write("\n")
        print(json.dumps({"status": "PASS", "runtime": "NOT RUN", "receipt": str(path)}), flush=True)
        return 0
    except (Rejected, OSError, ValueError, KeyError, TypeError, AttributeError,
            UnicodeError, subprocess.SubprocessError) as exc:
        print(f"native receive qualification rejected: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
