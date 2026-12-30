#!/usr/bin/env python3
"""Isolated pinned ESP32 TLSP deletion API compile/link only; NEVER execute or flash."""
import argparse
import json
import os
from pathlib import Path
import re
import shlex
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
from build_qualification import CANDIDATE, ROOT, verify_checkout, git_text
from audit_qualification import (Rejected, require, read_local, sha, git_blob, strict_json,
                                 config_values, expand_sdk_response, verify_elf, verify_image, verify_partitions)
from qualify_esp_dsp import (NativeELF, separate, object_rel, map_member, map_data_member,
                             object_symbol, pointer_witness, MAX_DB, MAX_ARTIFACT, SDK_TREE)

PROJECT = "luma_esp_tlsp_deletion_qualification_not_product"
PROJECT_PATH = "qualification/esp-tlsp-deletion"
MAIN = PROJECT_PATH + "/main/"
ENTRY, PROBE, CALLBACK = (MAIN + name for name in ("tlsp_deletion_entry.cpp", "tlsp_deletion_link.cpp", "tlsp_deletion_callback.cpp"))
HEADER = MAIN + "tlsp_deletion_link.hpp"
SYMBOL = "luma_tlsp_deletion_link_probe"
CALLBACK_SYMBOL = "luma_tlsp_deletion_callback_witness"
LAYOUT = "luma_tlsp_deletion_target_layout"
APIS = ("pvTaskGetThreadLocalStoragePointer", "vTaskSetThreadLocalStoragePointerAndDelCallback")
HOOK = "vPortTCBPreDeleteHook"
FREERTOS = "components/freertos/"
TASKS = FREERTOS + "FreeRTOS-Kernel/tasks.c"
PORT = FREERTOS + "FreeRTOS-Kernel/portable/xtensa/port.c"
SDK_BLOBS = {
    FREERTOS + "CMakeLists.txt": "23187c5c3b62b74077fad097877587cecbcc290b",
    FREERTOS + "Kconfig": "7df72816bff068275caf7593f3f2afaf35789462",
    FREERTOS + "config/include/freertos/FreeRTOSConfig.h": "4634a2dec086b823e4994e2dad391ead7cc5180e",
    FREERTOS + "FreeRTOS-Kernel/include/freertos/FreeRTOS.h": "cc7cff29f9f364a8c564089f97d11777df3a6c85",
    FREERTOS + "FreeRTOS-Kernel/include/freertos/task.h": "a52179fccd3abb2515e13a7e5e153239a7d1a181",
    FREERTOS + "esp_additions/include/freertos/idf_additions.h": "a56504f79499584dae957867b5a7d7e2678e6571",
    FREERTOS + "esp_additions/freertos_tasks_c_additions.h": "ace35fcf59d64271766526ac5fd27dfedce2f24a",
    FREERTOS + "FreeRTOS-Kernel/portable/xtensa/include/freertos/portmacro.h": "34f387ff25c766b5acf2d2ccd4b7ab76be31f56d",
    TASKS: "ee5b800eabd136efded02fdcfb179f6a07ef4495",
    PORT: "558475de23195c8dec5b86251f1cda5156152118",
    "components/pthread/pthread_local_storage.c": "a9e17a7a6806d1548df0a544226f0fe6bcd06d56",
}
SLOT_CONFIG = {
    "CONFIG_FREERTOS_THREAD_LOCAL_STORAGE_POINTERS": "2",
    "CONFIG_FREERTOS_TLSP_DELETION_CALLBACKS": "y",
    "CONFIG_FREERTOS_NUMBER_OF_CORES": "2",
}
DISABLED = ("CONFIG_IDF_TARGET_ESP32C3", "CONFIG_COMPILER_CXX_EXCEPTIONS", "CONFIG_COMPILER_CXX_RTTI",
            "CONFIG_FREERTOS_SMP", "CONFIG_FREERTOS_UNICORE", "CONFIG_SPIRAM", "CONFIG_ESP_REV_NEW_CHIP_TEST")


def sdk_identity(sdk):
    identity = verify_checkout(sdk, CANDIDATE)
    require(identity["tree"] == SDK_TREE, "TLSP SDK exact tree")
    checked = {}
    for rel, blob in SDK_BLOBS.items():
        data = read_local(sdk, rel, 4 * 1024 * 1024)
        require(git_blob(data) == blob, "TLSP pinned SDK source mismatch: " + rel)
        checked[rel] = {"git_blob": blob, "sha256": sha(data)}
    return {**identity, "selected_inputs": checked}


def check_config(raw, header):
    conf = config_values(raw)
    for key, value in {**SLOT_CONFIG, "CONFIG_IDF_TARGET": '"esp32"', "CONFIG_IDF_TARGET_ESP32": "y",
                       "CONFIG_ESPTOOLPY_FLASHSIZE_4MB": "y", "CONFIG_COMPILER_OPTIMIZATION_SIZE": "y",
                       "CONFIG_LIBC_PICOLIBC": "y", "CONFIG_PARTITION_TABLE_CUSTOM": "y",
                       "CONFIG_PARTITION_TABLE_MD5": "y",
                       "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME": '"../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"'}.items():
        require(conf.get(key) == value, "TLSP resolved config mismatch: " + key)
    for key in DISABLED:
        require(conf.get(key, "n") == "n", "TLSP unexpected resolved config: " + key)
    require(int(conf.get("CONFIG_PARTITION_TABLE_OFFSET", "-1"), 0) == 0xe000 and
            int(conf.get("CONFIG_ESP_MAIN_TASK_STACK_SIZE", "-1"), 0) == 8192, "TLSP config bounds")
    low, high = int(conf.get("CONFIG_ESP32_REV_MIN_FULL", "-1"), 0), int(conf.get("CONFIG_ESP_REV_MAX_FULL", "-1"), 0)
    require(low == 300 and int(conf.get("CONFIG_ESP_REV_MIN_FULL", "-1"), 0) == low and
            301 <= high <= 65535, "TLSP revision scope")
    keys = {*SLOT_CONFIG, *DISABLED}
    definitions = {}
    for line in header.decode("ascii").splitlines():
        match = re.fullmatch(r"\s*#\s*define\s+(CONFIG_[A-Z0-9_]+)(?:\s+(.*))?", line)
        if match and match[1] in keys:
            require(match[1] not in definitions, "duplicate TLSP generated config definition")
            definitions[match[1]] = match[2]
    require(definitions == {key: "1" if val == "y" else val for key, val in SLOT_CONFIG.items()},
            "TLSP generated config mismatch")
    return low, high, {"sdkconfig": {k: conf[k] if k in conf else "n" for k in sorted(keys)}, "generated": definitions}


def compile_rows(raw, root, sdk, build):
    expected = {root / rel: (rel, "main") for rel in (ENTRY, PROBE, CALLBACK)}
    expected.update({sdk / rel: (rel, "freertos") for rel in (TASKS, PORT)})
    found, hashes, compilers = {}, {}, {}
    rows = strict_json(raw)
    require(isinstance(rows, list) and rows, "TLSP compile DB shape")
    cpp = None
    for row in rows:
        cwd = Path(row["directory"]).resolve(strict=True)
        src = (cwd / row["file"]).resolve(strict=True)
        if src not in expected:
            require(not src.is_relative_to(root) and (src.is_relative_to(sdk) or src.is_relative_to(build)),
                    "unexpected TLSP first-party or external TU: " + str(src))
            continue
        rel, owner = expected[src]
        require(rel not in found and cwd == build, "duplicate TLSP source or wrong build directory")
        argv = row.get("arguments") or shlex.split(row["command"])
        require(isinstance(argv, list) and argv and all(isinstance(arg, str) for arg in argv), "TLSP compile argv")
        compiler = Path(argv[0])
        accepted = ("xtensa-esp32-elf-g++", "xtensa-esp32-elf-c++") if owner == "main" else ("xtensa-esp32-elf-gcc",)
        require(compiler.is_absolute() and compiler.name in accepted, "TLSP exact compiler identity")
        executable = compiler.resolve(strict=True)
        require(executable.is_file() and 0 < executable.stat().st_size <= 64 * 1024 * 1024, "TLSP compiler size")
        compilers[str(executable)] = sha(executable.read_bytes())
        if owner == "main":
            cpp = compiler
            argv = expand_sdk_response(argv, cwd, build, ("cxxflags",), hashes, "TLSP compile")
            standards = [arg for arg in argv if arg.startswith("-std=")]
            opts = [arg for arg in argv if re.fullmatch(r"-O(?:[0-9sgz]|fast)?", arg)]
            require(standards and standards[-1] == "-std=c++20" and opts and opts[-1] == "-Os" and
                    {"-fno-exceptions", "-fno-rtti", "-DLUMA_TLSP_DELETION_LINK_QUALIFICATION_ONLY=1"} <= set(argv) and
                    not {"-fexceptions", "-frtti", "-ffast-math", "-Ofast", "-flto", "-flto=auto"}.intersection(argv),
                    "TLSP first-party effective flags")
        require(argv.count("-c") == 1 and argv.index("-c") + 1 < len(argv) and
                (cwd / argv[argv.index("-c") + 1]).resolve(strict=True) == src, "TLSP exact compiled source")
        found[rel] = {"source": rel, "source_sha256": sha(src.read_bytes()),
                      "object": object_rel(build, cwd, argv, src.name, owner)}
    require(set(found) == {rel for rel, _ in expected.values()} and cpp is not None, "TLSP missing selected compile rows")
    version = subprocess.run([str(cpp), "-dumpfullversion"], check=True, capture_output=True, text=True, timeout=20)
    require(version.stdout.strip() == "15.2.0", "TLSP compiler version")
    return {"selected_rows": found, "first_party_translation_units": 3, "sdk_selected_compile_db_rows": 2,
            "compiler_sha256": compilers, "response_sha256": hashes, "compiler": version.stdout.strip()}, cpp


def layout_record(raw, elf, linked):
    sym, sec, off = object_symbol(elf, LAYOUT, 48, linked, writable=None if linked else False)
    require(sec.name == ".flash.rodata" if linked else sec.name.startswith(".rodata"), "TLSP layout named section")
    require(sec.kind == 1 and not sec.flags & 4 and sec.offset + off + sym.size <= len(raw),
            "TLSP layout file-backed nonexecutable data")
    values = struct.unpack_from("<12I", raw, sec.offset + off)
    require(values == (0x4c544c53, 1, 1, 2, 4, 1, 4, 4, 4, 4, 4, 2), "TLSP exact target layout")
    return dict(zip(("magic", "schema", "candidate_slot", "user_slots", "physical_backing_slots", "callbacks_enabled",
                     "task_handle_bytes", "base_type_bytes", "callback_index_bytes", "data_pointer_bytes",
                     "callback_pointer_bytes", "cores"), values))


def direct_refs(obj, name):
    ids = [i for i,s in enumerate(obj.symbols) if s.name == name and s.section == 0 and s.binding == 1]
    require(len(ids) == 1, "TLSP direct undefined symbol ambiguity: " + name)
    rows = [{"section": obj.sections[r.section].name, "offset": r.offset, "type": r.kind}
            for r in obj.relocations if r.symbol == ids[0] and r.kind]
    require(rows, "TLSP direct relocation missing: " + name)
    return rows


def dependencies(root, sdk, build, selected, obj):
    result = subprocess.run(["ninja", "-C", str(build), "-t", "deps", obj], check=True, capture_output=True, text=True, timeout=120)
    require(result.stdout and len(result.stdout) <= 1024 * 1024 and not result.stderr, "TLSP ninja dependency receipt")
    paths = [(build / row.strip()).resolve(strict=True) for row in result.stdout.splitlines() if row.startswith("    ")]
    required = [build / "config/sdkconfig.h"]
    if selected in (ENTRY, PROBE, CALLBACK):
        required.append(root / HEADER)
    if selected == TASKS:
        required.append(sdk / (FREERTOS + "esp_additions/freertos_tasks_c_additions.h"))
    required += [sdk / p for p in SDK_BLOBS if p.endswith(("/FreeRTOSConfig.h", "/FreeRTOS.h", "/task.h", "/portmacro.h"))]
    if selected in (ENTRY, PROBE, CALLBACK):
        required.append(sdk / (FREERTOS + "esp_additions/include/freertos/idf_additions.h"))
    require(all(paths.count(p) == 1 for p in required), "TLSP exact selected dependencies: " + selected)
    require(all(p.is_file() for p in paths), "TLSP invalid dependency path")
    if selected in (ENTRY, PROBE, CALLBACK):
        data = read_local(root, HEADER, 1024 * 1024)
        require(git_blob(data) == git_text(root, "rev-parse", "HEAD:" + HEADER), "TLSP first-party header blob mismatch")
    return {"dependency_count": len(paths), "ninja_deps_sha256": sha(result.stdout.encode("utf-8")),
            "required_paths": [{"path": str(p), "sha256": sha(p.read_bytes())} for p in required]}


def inspect_outputs(root, sdk, build):
    paths = ["compile_commands.json", "sdkconfig", "config/sdkconfig.h", PROJECT + ".elf", PROJECT + ".map",
             PROJECT + ".bin", "partition_table/partition-table.bin"]
    raw = {p: read_local(build, p, MAX_DB if p == "compile_commands.json" else MAX_ARTIFACT) for p in paths}
    low, high, config = check_config(raw["sdkconfig"], raw["config/sdkconfig.h"])
    compile_info, cpp = compile_rows(raw["compile_commands.json"], root, sdk, build)
    objects = {k: row["object"] for k,row in compile_info["selected_rows"].items()}
    for p in objects.values():
        raw[p] = read_local(build, p, MAX_ARTIFACT)
    entry, probe, callback, tasks, port = (NativeELF(raw[objects[k]], 1) for k in (ENTRY, PROBE, CALLBACK, TASKS, PORT))
    linked = NativeELF(raw[PROJECT + ".elf"], 2)
    map_text = raw[PROJECT + ".map"].decode("utf-8")
    main = entry.function("app_main")
    probe_fn = probe.function(SYMBOL)
    callback.function(CALLBACK_SYMBOL)
    require(set(entry.undefined_names()) == {SYMBOL, LAYOUT}, "TLSP entry must solely retain addresses")
    entry_refs = pointer_witness(entry, main, (SYMBOL, LAYOUT))
    require(set(probe.undefined_names()) == {*APIS, CALLBACK_SYMBOL}, "TLSP exact probe external references")
    require(not callback.undefined_names(), "TLSP callback must have no direct external references")
    api_refs = {name: direct_refs(probe, name) for name in (*APIS, CALLBACK_SYMBOL)}
    main_arch, sdk_arch = "esp-idf/main/libmain.a", "esp-idf/freertos/libfreertos.a"
    maps = {name: map_member(map_text, linked.function(name, True), main_arch, Path(rel).name + ".obj", build)
            for name, rel in (("app_main", ENTRY), (SYMBOL, PROBE), (CALLBACK_SYMBOL, CALLBACK))}
    for name in APIS:
        tasks.function(name)
        maps[name] = map_member(map_text, linked.function(name, True), sdk_arch, Path(TASKS).name + ".obj", build)
    port.function(HOOK)
    maps[HOOK] = map_member(map_text, linked.function(HOOK, True), sdk_arch, Path(PORT).name + ".obj", build)
    hook_refs = direct_refs(tasks, HOOK)
    layout = layout_record(raw[objects[PROBE]], probe, False)
    require(layout == layout_record(raw[PROJECT + ".elf"], linked, True), "TLSP layout link value mismatch")
    _, input_sec, _ = object_symbol(probe, LAYOUT, 48, False, writable=False)
    ls, out_sec, _ = object_symbol(linked, LAYOUT, 48, True)
    lm = map_data_member(map_text, ls, main_arch, Path(PROBE).name + ".obj", build)
    require(lm["section"] == input_sec.name, "TLSP exact layout input map section")
    lm.update({"input_section_flags": input_sec.flags, "output_section": out_sec.name, "output_section_flags": out_sec.flags})

    # Statically verify no call instruction in first-party app_main or callback.
    # These are dedicated single-function TUs. Do not execute any target output.
    tool = cpp.parent / "xtensa-esp32-elf-objdump"
    disassembly = {}
    for selected, name in ((ENTRY, "app_main"), (CALLBACK, CALLBACK_SYMBOL), (PROBE, SYMBOL), (PORT, HOOK)):
        result = subprocess.run([str(tool), "-dr", "--disassemble=" + name, str(build / objects[selected])],
                                check=True, capture_output=True, timeout=120)
        require(0 < len(result.stdout) <= 4 * 1024 * 1024 and not result.stderr, "TLSP target disassembly receipt")
        asm = result.stdout.decode("utf-8")
        require(f"<{name}>:" in asm, "TLSP missing disassembled function: " + name)
        calls = re.findall(r"\bcallx?(?:0|4|8|12)\b", asm)
        if selected in (ENTRY, CALLBACK):
            require(not calls, "TLSP inert function contains call instruction")
        else:
            require(calls, "TLSP expected call instruction not observed")
        disassembly[name] = {"sha256": sha(result.stdout), "bytes": len(result.stdout), "call_instruction_count": len(calls)}
    image = verify_image(raw[PROJECT + ".bin"], "esp32", low, high, verify_elf(raw[PROJECT + ".elf"], "esp32"))
    partitions = verify_partitions(raw["partition_table/partition-table.bin"],
                                   read_local(root, "docs/research/DUAL_PARTITIONS_CANDIDATE.csv", 1024 * 1024))
    report = {"compile": compile_info, "config": config, "layout": layout, "layout_record_linked": lm,
              "linked_symbol_owners": maps, "probe_object_bytes": probe_fn.size,
              "entry_address_only_relocations": entry_refs, "direct_probe_relocations": api_refs,
              "tasks_tcb_hook_direct_relocations": hook_refs, "target_disassembly": disassembly,
              "selected_dependencies": {rel: dependencies(root, sdk, build, rel, obj) for rel, obj in objects.items()},
              "image": image, "partitions": partitions, "output_sha256": {p: sha(data) for p, data in raw.items()}}
    require(all(read_local(build, p, MAX_DB if p == "compile_commands.json" else MAX_ARTIFACT) == data
                for p, data in raw.items()), "TLSP output changed during audit")
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args(argv)
    try:
        require(sys.platform == "linux" and args.output.is_absolute(), "Linux absolute output required")
        os.environ.update(GIT_OPTIONAL_LOCKS="0", PYTHONDONTWRITEBYTECODE="1")
        sdk_value = os.environ.get("IDF_PATH")
        require(sdk_value, "active verified SDK required")
        sdk = Path(sdk_value).resolve(strict=True)
        require(sdk.is_dir() and separate(ROOT, sdk), "separate SDK checkout required")
        require(not os.path.lexists(args.output), "fresh output required")
        out = args.output.parent.resolve(strict=True) / args.output.name
        require(out.name == "esp32" and all(separate(out, p) for p in (ROOT, sdk)), "separate esp32 output")
        source_id, sdk_id = verify_checkout(ROOT, args.source_commit), sdk_identity(sdk)
        out.mkdir(exist_ok=False)
        command = [sys.executable, str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(ROOT / PROJECT_PATH),
                   "-B", str(out), "-DLUMA_BUILD_MODE=esp-tlsp-deletion-qualification", "-DIDF_TARGET=esp32",
                   "-DSDKCONFIG=" + str(out / "sdkconfig"), "build"]
        print(command, flush=True)
        result = subprocess.run(command, check=False, env=dict(os.environ, IDF_COMPONENT_MANAGER="0", PYTHONDONTWRITEBYTECODE="1"))
        if result.returncode:
            return result.returncode
        report = inspect_outputs(ROOT, sdk, out)
        require(verify_checkout(ROOT, args.source_commit) == source_id and sdk_identity(sdk) == sdk_id, "TLSP checkout changed")
        receipt = {"schema": 1, "kind": "esp-tlsp-deletion-isolated-compile-link-only", "status": "PASS", "target": "esp32",
                   "source_checkout": source_id, "sdk_checkout": sdk_id, **report,
                   "candidate_slot_ownership": "ISOLATED QUALIFICATION ONLY; PRODUCT NOT RESERVED",
                   "managed_component_manager": "disabled", "physical": "NOT RUN", "sdk_operation_execution": "NOT RUN",
                   "native_task_creation_or_deletion": "NOT RUN", "native_deletion_callback_execution": "NOT RUN",
                   "task_lifetime_or_identity": "NOT ATTESTED", "tcb_reclamation": "NOT ATTESTED",
                   "producer_quiescence": "NOT ATTESTED", "product_composition": "NOT RUN", "flash_authorized": False}
        with (out / "esp_tlsp_deletion_qualification.json").open("x", encoding="utf-8") as fp:
            json.dump(receipt, fp, indent=2, sort_keys=True); fp.write("\n")
        print(json.dumps({"status": "PASS", "runtime": "NOT RUN", "receipt": str(out / "esp_tlsp_deletion_qualification.json")}), flush=True)
        return 0
    except (Rejected, OSError, ValueError, KeyError, TypeError, AttributeError, UnicodeError, struct.error, subprocess.SubprocessError) as exc:
        print(f"TLSP qualification rejected: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
