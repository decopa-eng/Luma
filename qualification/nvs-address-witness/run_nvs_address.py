#!/usr/bin/env python3
"""Strict build-only selected NVS address witness. Never runs the application."""
import argparse
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from build_qualification import CANDIDATE, verify_checkout
from audit_qualification import (Rejected, require, read_local, sha, git_blob,
                                 strict_json, config_values, expand_sdk_response,
                                 verify_elf, verify_image, verify_partitions)
# Read-only range/owner helpers already used by EV132's isolated link witness.
# No transport source or build is selected by importing the validators.
from qualify_sdk_transport import linked_function, map_member, object_rel
sys.path.insert(0, str(ROOT / "tools/architecture_guard"))
from native_symbols import NativeELF

SDK_TREE = "798452144f9675ca32cd3700eac2f0b961da279a"
COMPILER_SHA256 = "f556eb8b42ff8c0bb748243afa391a216b3482b7d3724e5c2aa6870952b76b74"
PROJECT = "luma_nvs_address_qualification_not_product"
Q = ROOT / "qualification/nvs-address-witness"
MAIN_SOURCE = "qualification/nvs-address-witness/main/nvs_address_witness.cpp"
VENDOR_SOURCE = "components/nvs_flash/src/nvs_api.cpp"
MAIN_ARCHIVE = "esp-idf/main/libmain.a"
VENDOR_ARCHIVE = "esp-idf/nvs_flash/libnvs_flash.a"
SYMBOLS = ("nvs_open", "nvs_get_blob", "nvs_set_blob", "nvs_commit", "nvs_close")
SDK_BLOBS = {
    "components/nvs_flash/include/nvs.h": "c6c50f61a05dc4ba7b994ac60a32d7496d3b5dda",
    VENDOR_SOURCE: "18f5229717792da563ebb8c5dc880e1983d75a31",
    "components/nvs_flash/CMakeLists.txt": "d657ad7d3ffa838f48d3ff4a7d90f315319dd784",
    "components/nvs_flash/Kconfig": "9c024b3ac51728686132759d5f8ddab6a92b21f8",
}
MAX_ARTIFACT = 64 * 1024 * 1024
MAX_DB = 128 * 1024 * 1024


def separate(a, b):
    return not a.is_relative_to(b) and not b.is_relative_to(a)


def sdk_identity(sdk):
    info = verify_checkout(sdk, CANDIDATE)
    require(info["tree"] == SDK_TREE, "NVS pinned SDK tree")
    selected = {}
    for rel, blob in SDK_BLOBS.items():
        raw = read_local(sdk, rel, 2 * 1024 * 1024)
        require(git_blob(raw) == blob, "NVS pinned input: " + rel)
        selected[rel] = {"git_blob": blob, "sha256": sha(raw)}
    return {**info, "selected_inputs": selected}


def check_config(raw):
    c = config_values(raw)
    for key, value in {
        "CONFIG_IDF_TARGET": '"esp32"', "CONFIG_IDF_TARGET_ESP32": "y",
        "CONFIG_ESPTOOLPY_FLASHSIZE_4MB": "y", "CONFIG_COMPILER_OPTIMIZATION_SIZE": "y",
        "CONFIG_LIBC_PICOLIBC": "y", "CONFIG_PARTITION_TABLE_CUSTOM": "y",
        "CONFIG_PARTITION_TABLE_MD5": "y",
        "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME": '"../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"',
    }.items():
        require(c.get(key) == value, "NVS config mismatch: " + key)
    for key in ("CONFIG_IDF_TARGET_ESP32C3", "CONFIG_COMPILER_CXX_EXCEPTIONS",
                "CONFIG_COMPILER_CXX_RTTI", "CONFIG_SPIRAM", "CONFIG_ESP_REV_NEW_CHIP_TEST",
                "CONFIG_LIBC_NEWLIB", "CONFIG_COMPILER_OPTIMIZATION_PERF",
                "CONFIG_COMPILER_OPTIMIZATION_DEBUG", "CONFIG_COMPILER_OPTIMIZATION_NONE"):
        require(c.get(key, "n") == "n", "NVS config enabled: " + key)
    require(int(c.get("CONFIG_PARTITION_TABLE_OFFSET", "-1"), 0) == 0xe000 and
            int(c.get("CONFIG_ESP_MAIN_TASK_STACK_SIZE", "-1"), 0) == 8192,
            "NVS qualification config bounds")
    low = int(c.get("CONFIG_ESP32_REV_MIN_FULL", "-1"), 0)
    high = int(c.get("CONFIG_ESP_REV_MAX_FULL", "-1"), 0)
    require(low == 300 and int(c.get("CONFIG_ESP_REV_MIN_FULL", "-1"), 0) == low and
            301 <= high <= 65535, "NVS board revision envelope")
    return low, high


def check_flags(argv, first_party):
    standards = [a for a in argv if a.startswith("-std=")]
    opts = [a for a in argv if re.fullmatch(r"-O(?:[0-9sgz]|fast)?", a)]
    require(standards and opts, "NVS selected compile standard/optimization missing")
    if first_party:
        require(standards[-1] == "-std=c++20" and opts[-1] == "-Os" and
                {"-fno-exceptions", "-fno-rtti", "-DLUMA_NVS_ADDRESS_QUALIFICATION_ONLY=1"} <= set(argv) and
                not {"-fexceptions", "-frtti", "-ffast-math", "-Ofast", "-flto", "-flto=auto"}.intersection(argv),
                "NVS first-party effective C++20 size flags")
    else:
        require("-DLUMA_NVS_ADDRESS_QUALIFICATION_ONLY=1" not in argv,
                "NVS qualification marker in SDK compile")
    return {"standard": standards[-1], "optimization": opts[-1]}


def inspect_compile_db(raw, root, sdk, build):
    expected = {root / MAIN_SOURCE: MAIN_ARCHIVE, sdk / VENDOR_SOURCE: VENDOR_ARCHIVE}
    found, hashes, compilers = {}, {}, {}
    rows = strict_json(raw)
    require(isinstance(rows, list) and rows, "NVS compile DB shape")
    sdk_rows = 0
    for row in rows:
        cwd = Path(row["directory"]).resolve(strict=True)
        src = (cwd / row["file"]).resolve(strict=True)
        if src.is_relative_to(sdk):
            sdk_rows += 1
        elif src.is_relative_to(root):
            require(src == root / MAIN_SOURCE, "unexpected first-party NVS TU")
        else:
            require(src.is_relative_to(build), "unexpected external NVS compile source")
        if src not in expected:
            continue
        require(src not in found and cwd == build, "NVS duplicate selected source/wrong working directory")
        argv = row.get("arguments") or shlex.split(row["command"])
        require(isinstance(argv, list) and argv and all(isinstance(a, str) for a in argv), "NVS compile arguments")
        compiler = Path(argv[0])
        require(compiler.is_absolute() and compiler.name in ("xtensa-esp32-elf-g++", "xtensa-esp32-elf-c++"),
                "NVS selected Xtensa C++ compiler")
        actual = compiler.resolve(strict=True)
        digest = sha(read_local(actual.parent, actual.name, MAX_ARTIFACT))
        require(digest == COMPILER_SHA256, "NVS selected compiler binary SHA-256")
        compilers[str(actual)] = digest
        argv = expand_sdk_response(argv, cwd, build, ("cxxflags",), hashes, "NVS selected compile")
        first = src == root / MAIN_SOURCE
        flags = check_flags(argv, first)
        require(argv.count("-c") == 1 and argv.index("-c") + 1 < len(argv) and
                (cwd / argv[argv.index("-c") + 1]).resolve(strict=True) == src, "NVS compile source argument")
        rel = MAIN_SOURCE if first else VENDOR_SOURCE
        found[src] = {"source": rel, "source_sha256": sha(src.read_bytes()),
                      "object": object_rel(build, cwd, argv, src.name, expected[src]), **flags}
    require(set(found) == set(expected), "NVS selected compile rows missing")
    return {"selected_rows": {v["source"]: v for v in found.values()}, "sdk_compile_db_rows": sdk_rows,
            "first_party_translation_units": 1, "compiler_sha256": compilers, "response_sha256": hashes}


def pointer_witness(obj, main):
    # Explicit exact allowlist for this isolated, never-executed witness only.
    # Production architecture guard is unchanged. No hidden direct API dependency.
    names = obj.undefined_names()
    require(set(names) == set(SYMBOLS) and len(names) == len(SYMBOLS),
            "NVS unexpected/missing first-party undefined symbols")
    literal = [i for i, s in enumerate(obj.sections) if s.name == ".literal.app_main"]
    require(len(literal) == 1, "NVS entry literal section missing/ambiguous")
    i = literal[0]
    require(any(r.kind and r.section == main.section and obj.symbols[r.symbol].section == i
                for r in obj.relocations), "NVS entry code lacks associated literal section relocation")
    seen, used_offsets = {}, set()
    for name in SYMBOLS:
        indices = [j for j, s in enumerate(obj.symbols) if s.name == name]
        require(len(indices) == 1 and obj.symbols[indices[0]].binding == 1 and
                obj.symbols[indices[0]].section == 0, "NVS exact undefined witness: " + name)
        rows = [r for r in obj.relocations if r.symbol == indices[0] and r.kind]
        require(len(rows) == 1 and rows[0].section == i and rows[0].kind == 1 and
                rows[0].offset % 4 == 0 and 0 <= rows[0].offset <= obj.sections[i].size - 4,
                "NVS literal address relocation: " + name)
        offset = rows[0].offset
        require(offset not in used_offsets, "NVS reused literal relocation offset")
        used_offsets.add(offset)
        seen[name] = {"section": obj.sections[i].name, "offset": offset, "type": 1}
    return seen


def inspect(root, sdk, build, sdk_inputs):
    names = ["compile_commands.json", "sdkconfig", PROJECT + ".elf", PROJECT + ".map",
             PROJECT + ".bin", "partition_table/partition-table.bin"]
    raw = {name: read_local(build, name, MAX_DB if name == "compile_commands.json" else MAX_ARTIFACT)
           for name in names}
    low, high = check_config(raw["sdkconfig"])
    compile_info = inspect_compile_db(raw["compile_commands.json"], root, sdk, build)
    rows = compile_info["selected_rows"]
    require(rows[VENDOR_SOURCE]["source_sha256"] == sdk_inputs[VENDOR_SOURCE]["sha256"],
            "NVS selected vendor source differs from pinned bytes")
    require(rows[MAIN_SOURCE]["source_sha256"] == sha(read_local(root, MAIN_SOURCE, 1024 * 1024)),
            "NVS selected first-party source mismatch")
    for row in rows.values():
        raw[row["object"]] = read_local(build, row["object"], MAX_ARTIFACT)
    obj = NativeELF(raw[rows[MAIN_SOURCE]["object"]], 1)
    witness = pointer_witness(obj, obj.function("app_main"))
    elf = raw[PROJECT + ".elf"]
    linked = NativeELF(elf, 2)
    text = raw[PROJECT + ".map"].decode("utf-8")
    report = {"app_main": map_member(text, linked_function(linked, "app_main"),
                                     MAIN_ARCHIVE, Path(MAIN_SOURCE).name + ".obj", build)}
    for name in SYMBOLS:
        report[name] = map_member(text, linked_function(linked, name), VENDOR_ARCHIVE,
                                  Path(VENDOR_SOURCE).name + ".obj", build)
    image = verify_image(raw[PROJECT + ".bin"], "esp32", low, high, verify_elf(elf, "esp32"))
    part = verify_partitions(raw["partition_table/partition-table.bin"],
                             read_local(root, "docs/research/DUAL_PARTITIONS_CANDIDATE.csv", 1024 * 1024))
    hashes = {name: sha(value) for name, value in raw.items()}
    for name, before in raw.items():
        require(read_local(build, name, MAX_DB if name == "compile_commands.json" else MAX_ARTIFACT) == before,
                "NVS inspected output changed")
    return {"compile": compile_info, "linked_symbol_owners": report,
            "entry_pointer_section_relocations": witness, "image": image, "partitions": part,
            "output_sha256": hashes, "first_party_undefined_symbols": obj.undefined_names()}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--source-commit", required=True)
    ap.add_argument("--output", required=True, type=Path, help="fresh absolute output parent outside checkouts")
    args = ap.parse_args()
    path = os.environ.get("IDF_PATH")
    require(sys.platform == "linux" and path and args.output.is_absolute(), "NVS active Linux SDK/output required")
    sdk = Path(path).resolve(strict=True)
    out = args.output.parent.resolve(strict=True) / args.output.name
    require(not os.path.lexists(args.output) and separate(ROOT, sdk) and
            separate(out, ROOT) and separate(out, sdk), "NVS fresh output outside both checkouts")
    src_before = verify_checkout(ROOT, args.source_commit)
    sdk_before = sdk_identity(sdk)
    out.mkdir(exist_ok=False)
    build = out / "esp32"
    cmd = [sys.executable, str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(Q),
           "-B", str(build), "-DLUMA_BUILD_MODE=nvs-address-qualification", "-DIDF_TARGET=esp32",
           "-DSDKCONFIG=" + str(build / "sdkconfig"), "build"]
    print("Isolated NVS type/address qualification compile/link:", cmd, flush=True)
    subprocess.run(cmd, env=dict(os.environ, IDF_COMPONENT_MANAGER="0", PYTHONDONTWRITEBYTECODE="1"), check=True)
    result = inspect(ROOT, sdk, build, sdk_before["selected_inputs"])
    require(verify_checkout(ROOT, args.source_commit) == src_before and sdk_identity(sdk) == sdk_before,
            "NVS source or SDK changed")
    receipt = {"schema": 1, "status": "PASS", "kind": "ISOLATED_NVS_TYPE_ADDRESS_COMPILE_LINK_ONLY",
               "source_checkout": src_before, "sdk_checkout": sdk_before,
               "command": cmd, **result, "api_calls_in_source": 0, "instruction_attestation": "NOT RUN",
               "storage_or_handle_runtime": "NOT RUN", "power_cut_and_recovery": "NOT RUN",
               "resource_admission": "NOT RUN", "signed_padded_size": "NOT RUN",
               "a09_acceptance": "NOT RUN", "physical": "NOT RUN", "product": "NOT RUN",
               "flash_authorized": False}
    with (out / "receipt.json").open("x", encoding="utf-8") as stream:
        json.dump(receipt, stream, indent=2, sort_keys=True)
        stream.write("\n")
    print(json.dumps({"status": "PASS", "receipt": str(out / "receipt.json"),
                      "address_count": len(SYMBOLS)}), flush=True)


if __name__ == "__main__":
    try:
        main()
    except (Rejected, OSError, ValueError, KeyError, TypeError, UnicodeError, subprocess.SubprocessError) as exc:
        print(f"NVS witness rejected: {exc}", file=sys.stderr, flush=True)
        sys.exit(1)

