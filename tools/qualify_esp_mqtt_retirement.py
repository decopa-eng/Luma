#!/usr/bin/env python3
"""Exact isolated native MQTT retirement compile/link qualification. NEVER execute or flash."""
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

MQTT_COMMIT = "2c3e1e0942afcc5b3cea2710ffe220fe699da02a"
MQTT_TREE = "f3b5a05eccfc42412d055f7afed8c02859565918"
PROJECT = "luma_esp_mqtt_retirement_qualification_not_product"
PROJECT_PATH = "qualification/esp-mqtt-retirement"
ENTRY = PROJECT_PATH + "/main/mqtt_retirement_entry.cpp"
PROBE = PROJECT_PATH + "/main/mqtt_retirement_link.cpp"
PROBE_HEADER = PROJECT_PATH + "/main/mqtt_retirement_link.hpp"
SYMBOL = "luma_mqtt_retirement_link_probe"
LAYOUT = "luma_mqtt_retirement_target_layout"
VENDOR_SOURCE = "mqtt_client.c"
APIS = ("esp_mqtt_client_stop", "esp_mqtt_client_unregister_event", "esp_mqtt_client_destroy")
VENDOR_SOURCES = (VENDOR_SOURCE, "lib/mqtt_msg.c", "lib/mqtt_outbox.c", "lib/platform_esp32_idf.c")
VENDOR_BLOBS = {
    "CMakeLists.txt": "8f86e9d257cc7470b361a25feda5c6278fd69969",
    "Kconfig": "d438858b9e7177a00a33540553f285f43d4e832e",
    "LICENSE": "a623b53ffcbf30742ce5b393d500f0a83e6f642c",
    "include/mqtt_client.h": "4627585bcd8054df8df9121161a20bfc5ea0154e",
    "mqtt_client.c": "dd0ca7f2146b3345471c769391943aa86551a4a2",
    "lib/mqtt_msg.c": "582fc92d80b1229b910851b728cbcf2ec72345c3",
    "lib/mqtt_outbox.c": "6e63b198e202824d7cf4cb472e8e0888eaf6c21b",
    "lib/platform_esp32_idf.c": "a84e6fbf65b39114d58f39a62b1f277e64aef820"
}
HEADERS = (PROBE_HEADER, "firmware/main/mqtt_retirement_executor.hpp",
           "firmware/main/mqtt_retirement_mailbox.hpp", "firmware/main/mqtt_native_retirement.hpp",
           "firmware/main/mqtt_callback_session.hpp",
           "firmware/components/contracts/include/luma/contracts/result.hpp",
           "firmware/components/platform/include/luma/platform/callback_fence.hpp")


def vendor_identity(mqtt):
    identity = verify_checkout(mqtt, MQTT_COMMIT)
    require(identity["tree"] == MQTT_TREE and
            not git_text(mqtt, "status", "--porcelain", "--untracked-files=all", "--ignored"),
            "MQTT pinned tree or dirty checkout")
    selected = {}
    for rel, blob in VENDOR_BLOBS.items():
        raw = read_local(mqtt, rel, 4 * 1024 * 1024)
        require(git_blob(raw) == blob, "MQTT pinned file mismatch: " + rel)
        selected[rel] = {"git_blob": blob, "sha256": sha(raw)}
    return {**identity, "selected_inputs": selected}


def check_config(raw):
    conf = config_values(raw)
    for key, value in {
        "CONFIG_IDF_TARGET": '"esp32"', "CONFIG_IDF_TARGET_ESP32": "y",
        "CONFIG_ESPTOOLPY_FLASHSIZE_4MB": "y", "CONFIG_COMPILER_OPTIMIZATION_SIZE": "y",
        "CONFIG_LIBC_PICOLIBC": "y", "CONFIG_MQTT_PROTOCOL_311": "y", "CONFIG_MQTT_TRANSPORT_SSL": "y",
        "CONFIG_PARTITION_TABLE_CUSTOM": "y", "CONFIG_PARTITION_TABLE_MD5": "y",
        "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME": '"../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"',
    }.items():
        require(conf.get(key) == value, "MQTT config mismatch: " + key)
    for key in ("CONFIG_IDF_TARGET_ESP32C3", "CONFIG_COMPILER_CXX_EXCEPTIONS", "CONFIG_COMPILER_CXX_RTTI",
                "CONFIG_SPIRAM", "CONFIG_ESP_REV_NEW_CHIP_TEST", "CONFIG_MQTT_PROTOCOL_5",
                "CONFIG_MQTT_USE_CUSTOM_CONFIG", "CONFIG_MQTT_CUSTOM_OUTBOX"):
        require(conf.get(key, "n") == "n", "MQTT unexpected config: " + key)
    require(int(conf.get("CONFIG_PARTITION_TABLE_OFFSET", "-1"), 0) == 0xe000 and
            int(conf.get("CONFIG_ESP_MAIN_TASK_STACK_SIZE", "-1"), 0) == 8192, "MQTT config bounds")
    low = int(conf.get("CONFIG_ESP32_REV_MIN_FULL", "-1"), 0)
    high = int(conf.get("CONFIG_ESP_REV_MAX_FULL", "-1"), 0)
    require(low == 300 and int(conf.get("CONFIG_ESP_REV_MIN_FULL", "-1"), 0) == low and
            301 <= high <= 65535, "MQTT revision scope")
    return low, high


def compile_rows(raw, root, sdk, mqtt, build):
    expected = {root / ENTRY: "main", root / PROBE: "main",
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
                    {"-fno-exceptions", "-fno-rtti", "-DLUMA_MQTT_RETIREMENT_LINK_QUALIFICATION_ONLY=1"} <= set(argv) and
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
    return {"selected_rows": {v["source"]: v for v in found.values()}, "first_party_translation_units": 2,
            "vendor_compile_db_rows": len(VENDOR_SOURCES), "compiler_sha256": compilers,
            "response_sha256": hashes, "compiler": result.stdout.strip()}, cpp


def layout_record(raw, elf, linked):
    sym, sec, off = object_symbol(elf, LAYOUT, 40, linked, writable=None if linked else False)
    require(sec.name == ".flash.rodata" if linked else sec.name.startswith(".rodata"),
            "MQTT layout exact named section")
    require(sec.kind == 1 and not sec.flags & 4 and sec.offset + off + sym.size <= len(raw),
            "MQTT layout file-backed nonexecutable data")
    values = struct.unpack_from("<10I", raw, sec.offset + off)
    magic, schema, mbsize, mbalign, exsize, exalign, opssize, regsize, ptr, handler = values
    require(magic == 0x4c4d5154 and schema == 1 and ptr == handler == 4 and
            mbalign in (4, 8, 16) and exalign in (4, 8, 16) and
            16 <= mbsize <= 128 and mbsize % mbalign == 0 and
            16 <= exsize <= 128 and exsize % exalign == 0 and
            16 <= opssize <= 64 and 16 <= regsize <= 64, "MQTT layout record shape")
    return dict(zip(("magic","schema","mailbox_bytes","mailbox_alignment","executor_bytes",
                     "executor_alignment","operations_bytes","registration_bytes","pointer_bytes","handler_bytes"), values))


def dependencies(root, mqtt, build, obj):
    result = subprocess.run(["ninja", "-C", str(build), "-t", "deps", obj], check=True,
                            capture_output=True, text=True, timeout=120)
    require(result.stdout and len(result.stdout) <= 1024*1024 and not result.stderr, "MQTT ninja dependency receipt")
    paths = [(build / row.strip()).resolve(strict=True) for row in result.stdout.splitlines() if row.startswith("    ")]
    require(all(paths.count(root / rel) == 1 for rel in HEADERS) and
            paths.count(mqtt / "include/mqtt_client.h") == 1, "MQTT exact selected header dependencies")
    observed = {}
    for rel in HEADERS:
        data = read_local(root, rel, 1024*1024)
        blob = git_text(root, "rev-parse", "HEAD:" + rel)
        require(git_blob(data) == blob, "MQTT first-party dependency blob mismatch")
        observed[rel] = {"git_blob": blob, "sha256": sha(data)}
    return {"selected_first_party_headers": observed, "dependency_count": len(paths),
            "ninja_deps_sha256": sha(result.stdout.encode("utf-8"))}


def inspect_outputs(root, sdk, mqtt, build):
    paths = ["compile_commands.json","sdkconfig",PROJECT+".elf",PROJECT+".map",
             PROJECT+".bin","partition_table/partition-table.bin"]
    raw = {p:read_local(build,p,MAX_DB if p=="compile_commands.json" else MAX_ARTIFACT) for p in paths}
    low, high = check_config(raw["sdkconfig"])
    compile_info, cpp = compile_rows(raw["compile_commands.json"],root,sdk,mqtt,build)
    objects = {k:row["object"] for k,row in compile_info["selected_rows"].items()}
    for p in objects.values():
        raw[p] = read_local(build,p,MAX_ARTIFACT)
    entry, probe, vendor = (NativeELF(raw[objects[k]],1) for k in (ENTRY,PROBE,VENDOR_SOURCE))
    linked = NativeELF(raw[PROJECT+".elf"],2)
    map_text = raw[PROJECT+".map"].decode("utf-8")
    main = entry.function("app_main")
    symbol = probe.function(SYMBOL)
    require(set(entry.undefined_names()) == {SYMBOL, LAYOUT}, "MQTT entry solely address witnesses")
    refs = pointer_witness(entry, main, (SYMBOL,LAYOUT))
    main_arch = "esp-idf/main/libmain.a"
    main_member = Path(PROBE).name+".obj"
    vendor_arch = "esp-idf/esp-mqtt/libesp-mqtt.a"
    vendor_member = Path(VENDOR_SOURCE).name+".obj"
    maps = {"app_main":map_member(map_text,linked.function("app_main",True), main_arch,Path(ENTRY).name+".obj",build),
            SYMBOL:map_member(map_text,linked.function(SYMBOL,True),main_arch,main_member,build)}
    undef = set(probe.undefined_names())
    require(set(APIS) <= undef and not {"malloc","calloc","free","realloc","memalign","_Znwj","_Znaj",
                "esp_mqtt_client_init","esp_mqtt_client_start","esp_mqtt_client_register_event","xTaskCreate",
                "xTaskCreatePinnedToCore","vTaskDelete"}.intersection(undef), "MQTT exact native direct refs")
    api_refs = {}
    for name in APIS:
        vendor.function(name)
        maps[name] = map_member(map_text,linked.function(name,True),vendor_arch,vendor_member,build)
        ids = [i for i,s in enumerate(probe.symbols) if s.name==name and s.section==0 and s.binding==1]
        require(len(ids)==1, "MQTT API undefined symbol ambiguity: "+name)
        relocs = [{"section":probe.sections[r.section].name,"offset":r.offset,"type":r.kind}
                  for r in probe.relocations if r.symbol==ids[0] and r.kind]
        require(relocs,"MQTT direct SDK API relocation missing: "+name)
        api_refs[name] = relocs
    lv = layout_record(raw[objects[PROBE]],probe,False)
    require(lv == layout_record(raw[PROJECT+".elf"],linked,True), "MQTT layout link value mismatch")
    _, input_sec, _ = object_symbol(probe,LAYOUT,40,False,writable=False)
    ls, out_sec, _ = object_symbol(linked,LAYOUT,40,True)
    lm = map_data_member(map_text,ls,main_arch,main_member,build)
    require(lm["section"] == input_sec.name,"MQTT exact layout input map section")
    lm.update({"input_section_flags":input_sec.flags,"output_section":out_sec.name,"output_section_flags":out_sec.flags})
    disasm_tool = cpp.parent/"xtensa-esp32-elf-objdump"
    result = subprocess.run([str(disasm_tool),"-dr",str(build/objects[PROBE])],check=True,capture_output=True,timeout=120)
    require(0 < len(result.stdout) <= 4*1024*1024 and not result.stderr,"MQTT target disassembly receipt")
    asm = result.stdout.decode("utf-8")
    atomic_instructions = {op:len(re.findall(r"\b"+op+r"\b",asm)) for op in ("s32c1i","memw")}
    helper_refs = sorted(name for name in undef if name.startswith("__atomic_") or name.startswith("__sync_"))
    require(atomic_instructions["s32c1i"] or helper_refs,"MQTT emitted compare/exchange witness missing")
    # Record real target instructions/helper references, not a cycle bound,
    # scheduler guarantee, lock-free progress proof or runtime execution.
    image = verify_image(raw[PROJECT+".bin"],"esp32",low,high,verify_elf(raw[PROJECT+".elf"],"esp32"))
    part = verify_partitions(raw["partition_table/partition-table.bin"],
                            read_local(root,"docs/research/DUAL_PARTITIONS_CANDIDATE.csv",1024*1024))
    report = {"compile":compile_info,"layout":lv,"layout_record_linked":lm,"linked_symbol_owners":maps,
              "probe_object_bytes":symbol.size,"entry_address_only_relocations":refs,
              "api_direct_relocations":api_refs,"probe_undefined_symbols":sorted(undef),
              "target_disassembly":{"sha256":sha(result.stdout),"bytes":len(result.stdout),
                        "instruction_counts":atomic_instructions,"external_atomic_helper_refs":helper_refs,
                        "runtime_progress_or_bound":"NOT ATTESTED"},
              "selected_dependencies":dependencies(root,mqtt,build,objects[PROBE]),
              "image":image,"partitions":part,"output_sha256":{p:sha(data) for p,data in raw.items()}}
    require(all(read_local(build,p,MAX_DB if p=="compile_commands.json" else MAX_ARTIFACT)==data
                for p,data in raw.items()),"MQTT build outputs changed during audit")
    return report


def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-commit",required=True)
    parser.add_argument("--esp-mqtt",required=True,type=Path)
    parser.add_argument("--output",required=True,type=Path)
    args=parser.parse_args(argv)
    try:
        require(sys.platform=="linux" and args.output.is_absolute() and args.esp_mqtt.is_absolute(),"Linux absolute paths required")
        os.environ.update(GIT_OPTIONAL_LOCKS="0",PYTHONDONTWRITEBYTECODE="1")
        sdk_value=os.environ.get("IDF_PATH")
        require(sdk_value,"active verified SDK required")
        sdk=Path(sdk_value).resolve(strict=True)
        mqtt=args.esp_mqtt.resolve(strict=True)
        require(mqtt.name=="esp-mqtt" and mqtt.is_dir() and sdk.is_dir() and
                separate(ROOT,sdk) and separate(ROOT,mqtt) and separate(sdk,mqtt),"separate pinned MQTT checkout")
        require(not os.path.lexists(args.output),"fresh output required")
        out=args.output.parent.resolve(strict=True)/args.output.name
        require(out.name=="esp32" and all(separate(out,p) for p in (ROOT,sdk,mqtt)),"separate esp32 output")
        source_id,sdk_id=verify_checkout(ROOT,args.source_commit),verify_checkout(sdk,CANDIDATE)
        require(sdk_id["tree"]==SDK_TREE,"SDK exact tree")
        mqtt_id=vendor_identity(mqtt)
        out.mkdir(exist_ok=False)
        command=[sys.executable,str(sdk/"tools/idf.py"),"-G","Ninja","-C",str(ROOT/PROJECT_PATH),
                 "-B",str(out),"-DLUMA_BUILD_MODE=esp-mqtt-retirement-qualification","-DIDF_TARGET=esp32",
                 "-DLUMA_ESP_MQTT_SOURCE="+str(mqtt),"-DSDKCONFIG="+str(out/"sdkconfig"),"build"]
        print(command,flush=True)
        result=subprocess.run(command,check=False,env=dict(os.environ,IDF_COMPONENT_MANAGER="0",PYTHONDONTWRITEBYTECODE="1"))
        if result.returncode: return result.returncode
        report=inspect_outputs(ROOT,sdk,mqtt,out)
        require(verify_checkout(ROOT,args.source_commit)==source_id and verify_checkout(sdk,CANDIDATE)==sdk_id and
                vendor_identity(mqtt)==mqtt_id,"MQTT checkout changed")
        receipt={"schema":1,"kind":"esp-mqtt-retirement-isolated-compile-link-only","status":"PASS","target":"esp32",
                 "source_checkout":source_id,"sdk_checkout":sdk_id,"mqtt_checkout":mqtt_id,**report,
                 "managed_component_manager":"disabled","physical":"NOT RUN","sdk_operation_execution":"NOT RUN",
                 "native_worker_task":"NOT RUN","native_callback_detach":"NOT RUN","runtime_network":"NOT RUN",
                 "product_composition":"NOT RUN","flash_authorized":False}
        with (out/"esp_mqtt_retirement_qualification.json").open("x",encoding="utf-8") as fp:
            json.dump(receipt,fp,indent=2,sort_keys=True);fp.write("\n")
        print(json.dumps({"status":"PASS","runtime":"NOT RUN","receipt":str(out/"esp_mqtt_retirement_qualification.json")}),flush=True)
        return 0
    except (Rejected,OSError,ValueError,KeyError,TypeError,AttributeError,UnicodeError,struct.error,subprocess.SubprocessError) as exc:
        print(f"MQTT qualification rejected: {exc}",file=sys.stderr)
        return 1

if __name__=="__main__":
    sys.exit(main())
