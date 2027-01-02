#!/usr/bin/env python3
"""Isolated ESP32 baseline/embedded compile/link and byte-placement witness.

No firmware execution, device, network server, release, or flash.
Consumes the existing exact clean SDK and repository checkout.
"""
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
from prepare_assets import PINNED, prepare, read_pinned, validate_member, sha

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from build_qualification import CANDIDATE, verify_checkout
from audit_qualification import (Rejected, require, read_local, strict_json, config_values,
                                 expand_sdk_response, verify_elf, verify_image, verify_partitions)
sys.path.insert(0, str(ROOT / "tools" / "architecture_guard"))
from native_symbols import NativeELF, forbid_undefined

SDK_TREE = "798452144f9675ca32cd3700eac2f0b961da279a"
PROJECT = "luma_web_ui_asset_qualification_not_product"
Q = ROOT / "qualification/web-ui-asset-witness"
MAIN = Q / "main/asset_witness.cpp"
ASSETS = ROOT / "qualification/web-ui-mock"
SYMBOLS = {name: "luma_qual_web_" + ident for name, (_, ident) in PINNED.items()}
MAX_ARTIFACT = 64 * 1024 * 1024
MAX_DB = 128 * 1024 * 1024
# ESP32 pinned SDK memory.ld.in blob 7e79c4ccf8852652ea431c405591d864ea5516a8:
# CONFIG_APP_BUILD_USE_FLASH_SECTIONS maps default_rodata_seg to drom0_0_seg.
DROM_START, DROM_END = 0x3f400020, 0x3f800000


def separate(a, b):
    return not a.is_relative_to(b) and not b.is_relative_to(a)


def config(raw):
    c = config_values(raw)
    for k, v in {
        "CONFIG_IDF_TARGET": '"esp32"', "CONFIG_IDF_TARGET_ESP32": "y",
        "CONFIG_APP_BUILD_USE_FLASH_SECTIONS": "y",
        "CONFIG_ESPTOOLPY_FLASHSIZE_4MB": "y", "CONFIG_COMPILER_OPTIMIZATION_SIZE": "y",
        "CONFIG_LIBC_PICOLIBC": "y", "CONFIG_PARTITION_TABLE_CUSTOM": "y",
        "CONFIG_PARTITION_TABLE_MD5": "y",
        "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME": '"../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"',
    }.items():
        require(c.get(k) == v, "asset resolved config mismatch: " + k)
    for k in ("CONFIG_IDF_TARGET_ESP32C3", "CONFIG_COMPILER_CXX_EXCEPTIONS",
              "CONFIG_COMPILER_CXX_RTTI", "CONFIG_SPIRAM", "CONFIG_ESP_REV_NEW_CHIP_TEST",
              "CONFIG_COMPILER_OPTIMIZATION_PERF", "CONFIG_COMPILER_OPTIMIZATION_DEBUG",
              "CONFIG_COMPILER_OPTIMIZATION_NONE", "CONFIG_LIBC_NEWLIB"):
        require(c.get(k, "n") == "n", "asset resolved config enabled: " + k)
    require(int(c.get("CONFIG_PARTITION_TABLE_OFFSET", "-1"), 0) == 0xe000 and
            int(c.get("CONFIG_ESP_MAIN_TASK_STACK_SIZE", "-1"), 0) == 8192,
            "asset qualification config bounds")
    low = int(c.get("CONFIG_ESP32_REV_MIN_FULL", "-1"), 0)
    high = int(c.get("CONFIG_ESP_REV_MAX_FULL", "-1"), 0)
    require(low == 300 and int(c.get("CONFIG_ESP_REV_MIN_FULL", "-1"), 0) == low
            and 301 <= high <= 65535, "board revision envelope")
    return c, low, high


def compiles(raw, sdk, build, generated, embedded):
    expected = {MAIN, generated} if embedded else {MAIN}
    seen, response, compilers = {}, {}, {}
    rows = strict_json(raw)
    require(isinstance(rows, list) and rows, "compile DB shape")
    for row in rows:
        cwd = Path(row["directory"]).resolve(strict=True)
        src = (cwd / row["file"]).resolve(strict=True)
        if src not in expected:
            require(src.is_relative_to(sdk) or src.is_relative_to(build),
                    "unexpected source outside SDK/build/specified witness: " + str(src))
            continue
        require(src not in seen and cwd == build, "duplicate/wrong first-party compile row")
        argv = row.get("arguments") or shlex.split(row["command"])
        require(isinstance(argv, list) and argv and all(isinstance(x, str) for x in argv),
                "compile DB argv")
        argv = expand_sdk_response(argv, cwd, build, ("cxxflags",), response, "asset compile")
        compiler = Path(argv[0])
        require(compiler.is_absolute() and compiler.name in ("xtensa-esp32-elf-g++", "xtensa-esp32-elf-c++"),
                "first-party Xtensa compiler")
        actual = compiler.resolve(strict=True)
        require(actual.is_file() and 0 < actual.stat().st_size <= MAX_ARTIFACT,
                "compiler file")
        compilers[str(actual)] = sha(actual.read_bytes())
        std = [x for x in argv if x.startswith("-std=")]
        opts = [x for x in argv if re.fullmatch(r"-O(?:[0-9sgz]|fast)?", x)]
        require(std and std[-1] == "-std=c++20" and opts and opts[-1] == "-Os" and
                {"-fno-exceptions", "-fno-rtti", "-DLUMA_WEB_ASSET_QUALIFICATION_ONLY=1"} <= set(argv)
                and not {"-fexceptions", "-frtti", "-flto", "-flto=auto", "-ffast-math", "-Ofast"}.intersection(argv),
                "effective witness C++20 size flags")
        require(("-DLUMA_WEB_ASSET_EMBEDDED=1" in argv) == embedded,
                "explicit embedded marker")
        require(argv.count("-c") == 1 and argv.index("-c") + 1 < len(argv)
                and (cwd / argv[argv.index("-c") + 1]).resolve(strict=True) == src,
                "compile actual source argument")
        require(argv.count("-o") == 1 and argv.index("-o") + 1 < len(argv), "compile object argument")
        obj = (cwd / argv[argv.index("-o") + 1]).resolve(strict=True)
        require(obj.is_relative_to(build) and obj.is_file(), "compile object placement")
        seen[src] = {"source_sha256": sha(src.read_bytes()), "object": obj.relative_to(build).as_posix()}
    require(set(seen) == expected, "witness compile rows missing")
    return {"rows": {p.name: v for p, v in seen.items()}, "compiler_sha256": compilers,
            "response_sha256": response}


def image_segments(raw):
    pos = 24
    for _ in range(raw[1]):
        addr, size = struct.unpack_from("<II", raw, pos)
        pos += 8
        yield addr, pos, size
        pos += size


def map_symbol(map_raw, name, value, size, build):
    text = map_raw.decode("utf-8")
    marker = "Linker script and memory map"
    require(text.count(marker) == 1, "GNU map marker")
    active = text.split(marker, 1)[1].split("Cross Reference Table", 1)[0]
    section = ".rodata." + name
    pattern = re.compile(r"(?m)^[ \t]+" + re.escape(section) +
                         r"(?:[ \t]+|[ \t]*\r?\n[ \t]+)(0x[0-9a-fA-F]+)[ \t]+"
                         r"(0x[0-9a-fA-F]+)[ \t]+([^\r\n]+?)[ \t]*$")
    archive = "esp-idf/main/libmain.a(assets.cpp.obj)"
    matches = [(int(a, 16), int(n, 16), owner) for a, n, owner in pattern.findall(active)]
    require(len(matches) == 1 and matches[0][:2] == (value, size)
            and matches[0][2] in (archive, str(build / archive)),
            "exact map asset input section/member: " + name)
    return {"input_section": section, "map_owner": archive,
            "virtual_address": value, "input_bytes": size}


def drom_range(address, size):
    return 0 < size and DROM_START <= address <= DROM_END - size


def input_asset(obj, raw, name, member):
    """Exact generated immutable relocatable input, independently of the linker."""
    section_name = ".rodata." + name
    symbols = [s for s in obj.symbols if s.name == name]
    indices = [i for i, s in enumerate(obj.sections) if s.name == section_name]
    require(len(symbols) == len(indices) == 1, "unique generated asset input symbol/section: " + name)
    sym, index = symbols[0], indices[0]
    sec = obj.sections[index]
    size = len(member)
    require(index > 0 and sym.kind == 1 and sym.binding == 1 and sym.section == index and
            sym.size == size and sym.value == 0 and sec.addr == 0 and sec.size == size,
            "generated asset input symbol/section extent: " + name)
    require(sec.kind == 1 and sec.flags == 2, "generated asset input must be allocatable immutable data: " +
            json.dumps({"symbol": name, "section_kind": sec.kind, "section_flags": sec.flags}, sort_keys=True))
    shoff, = struct.unpack_from("<I", raw, 32)
    shsize, shnum = struct.unpack_from("<HH", raw, 46)
    require(shsize == 40 and 0 < index < shnum and shoff >= 52 and
            shoff + shsize * shnum <= len(raw), "generated asset input section table")
    alignment, = struct.unpack_from("<I", raw, shoff + index * shsize + 32)
    require(alignment >= 4 and alignment & (alignment - 1) == 0 and sec.offset % alignment == 0,
            "generated asset input alignment: " + name)
    require(not any(r.section == index for r in obj.relocations), "generated asset input contains relocation: " + name)
    require(0 <= sec.offset <= len(raw) - size and raw[sec.offset:sec.offset + size] == member,
            "generated asset input bytes: " + name)
    return {"generated_input_section": section_name, "generated_input_section_flags": sec.flags,
            "generated_input_section_kind": sec.kind, "generated_input_section_alignment": alignment,
            "generated_input_symbol_bytes": size, "generated_input_file_offset": sec.offset,
            "generated_input_sha256": sha(member)}


def linked_asset(elf, elf_raw, image, map_raw, name, member, build):
    matches = [s for s in elf.symbols if s.name == name]
    require(len(matches) == 1, "exact asset symbol: " + name)
    sym = matches[0]
    size = len(member)
    require(sym.kind == 1 and sym.binding == 1 and sym.size == size and
            0 < sym.section < len(elf.sections) and sym.value % 4 == 0,
            "asset symbol extent/type/alignment")
    sec = elf.sections[sym.section]
    offset = sym.value - sec.addr
    # EV142C established that the SDK aggregate .flash.rodata output inherits
    # SHF_WRITE from other constituents. Only the independent generated input
    # must be immutable; the output must be file-backed, allocated, nonexec
    # and entirely in the exact pinned DROM interval. No runtime protection claim.
    require(sec.name == ".flash.rodata" and sec.kind == 1 and sec.flags in (2, 3)
            and drom_range(sec.addr, sec.size) and drom_range(sym.value, size)
            and 0 <= offset <= sec.size - size,
            "flash DROM section extent: " + json.dumps({
                "symbol": name, "symbol_address": sym.value, "symbol_bytes": size,
                "section": sec.name, "section_kind": sec.kind, "section_flags": sec.flags,
                "section_address": sec.addr, "section_bytes": sec.size,
                "offset": offset}, sort_keys=True))
    file_off = sec.offset + offset
    require(0 <= file_off <= len(elf_raw) - size and elf_raw[file_off:file_off + size] == member, "ELF asset bytes")
    # File-backed exact section/symbol address mapping to a unique nonexecuting
    # ELF load segment. Both R and aggregate RW flags may be recorded; these
    # describe ELF metadata, not runtime DROM access permissions.
    phoff, = struct.unpack_from("<I", elf_raw, 28)
    phsize, phnum = struct.unpack_from("<HH", elf_raw, 42)
    require(phsize == 32 and 0 < phnum <= 128 and phoff >= 52 and
            phoff + phsize * phnum <= len(elf_raw), "asset ELF load table")
    loads = []
    for i in range(phnum):
        ptype, off, va, _, filesz, memsz, flags, _ = struct.unpack_from("<8I", elf_raw, phoff + i * phsize)
        if ptype == 1 and va <= sym.value <= va + filesz - size and off + sym.value - va == file_off:
            loads.append({"flags": flags, "address": va, "file_offset": off,
                          "file_bytes": filesz, "memory_bytes": memsz})
    require(len(loads) == 1 and loads[0]["flags"] in (4, 6),
            "asset nonexecutable file-backed ELF load mapping: " + json.dumps(loads, sort_keys=True))
    load = loads[0]
    require(load["file_bytes"] <= load["memory_bytes"] and
            load["file_offset"] + load["file_bytes"] <= len(elf_raw) and
            load["address"] <= sec.addr <= load["address"] + load["file_bytes"] - sec.size and
            load["file_offset"] + sec.addr - load["address"] == sec.offset,
            "asset full output/file-backed ELF load extent")
    image_matches = [off + sym.value - va for va, off, n in image_segments(image)
                     if va <= sym.value <= va + n - size]
    require(len(image_matches) == 1 and image[image_matches[0]:image_matches[0] + size] == member,
            "exact asset bytes in corresponding ESP image segment")
    return {**map_symbol(map_raw, name, sym.value, size, build), "linked_output_section": sec.name,
            "linked_section_bytes": sec.size, "linked_section_address": sec.addr,
            "linked_section_kind": sec.kind, "linked_section_flags": sec.flags,
            "elf_load": load, "elf_file_offset": file_off, "image_file_offset": image_matches[0],
            "sha256": sha(member)}


def pointer_relocations(obj, names):
    main = obj.function("app_main")
    literals = {i for i, s in enumerate(obj.sections) if s.name == ".literal.app_main"}
    require(len(literals) <= 1, "entry literal ambiguity")
    report = {}
    for name in names:
        ids = [i for i, s in enumerate(obj.symbols) if s.name == name and s.section == 0 and s.binding == 1]
        require(len(ids) == 1, "asset entry symbol undefined/unique")
        sites = []
        for rel in obj.relocations:
            if rel.symbol != ids[0] or not rel.kind:
                continue
            if rel.section in literals:
                require(any(r.kind and r.section == main.section and obj.symbols[r.symbol].section == rel.section
                            for r in obj.relocations), "asset literal lacks associated code section relocation")
            elif rel.section != main.section:
                continue
            sites.append({"section": obj.sections[rel.section].name, "offset": rel.offset, "type": rel.kind})
        require(sites, "missing section-level asset referencing relocation")
        report[name] = sites
    require(set(forbid_undefined(obj)) == set(names), "unexpected direct witness dependencies")
    return report


def inspect(build, sdk, generated, members, embedded):
    names = ["compile_commands.json", "sdkconfig", PROJECT + ".elf", PROJECT + ".map",
             PROJECT + ".bin", "partition_table/partition-table.bin"]
    raw = {n: read_local(build, n, MAX_DB if n == "compile_commands.json" else MAX_ARTIFACT) for n in names}
    resolved, low, high = config(raw["sdkconfig"])
    ci = compiles(raw["compile_commands.json"], sdk, build, generated, embedded)
    for row in ci["rows"].values():
        name = row["object"]
        raw[name] = read_local(build, name, MAX_ARTIFACT)
    elf_raw = raw[PROJECT + ".elf"]
    elf = NativeELF(elf_raw, 2)
    entry = verify_elf(elf_raw, "esp32")
    elf.function("app_main", linked=True)
    image_raw = raw[PROJECT + ".bin"]
    image = verify_image(image_raw, "esp32", low, high, entry)
    parts = verify_partitions(raw["partition_table/partition-table.bin"],
                              read_local(ROOT, "docs/research/DUAL_PARTITIONS_CANDIDATE.csv", 1024 * 1024))
    linked_symbols = {s.name for s in elf.symbols if s.name.startswith("luma_qual_web_")}
    require(linked_symbols == (set(SYMBOLS.values()) if embedded else set()), "asset symbol closure")
    placements, refs = {}, {}
    if embedded:
        obj = NativeELF(raw[ci["rows"][MAIN.name]["object"]], 1)
        refs = pointer_relocations(obj, SYMBOLS.values())
        generated_raw = raw[ci["rows"][generated.name]["object"]]
        generated_obj = NativeELF(generated_raw, 1)
        require({s.name for s in generated_obj.symbols if s.name.startswith("luma_qual_web_")} == set(SYMBOLS.values()),
                "generated asset input symbol closure")
        require({s.name for s in generated_obj.sections if s.name.startswith(".rodata.luma_qual_web_")} ==
                {".rodata." + sym for sym in SYMBOLS.values()}, "generated asset input section closure")
        for name, sym in SYMBOLS.items():
            placements[name] = {**input_asset(generated_obj, generated_raw, sym, members[name]),
                                **linked_asset(elf, elf_raw, image_raw, raw[PROJECT + ".map"],
                                               sym, members[name], build)}
        intervals = sorted((v["virtual_address"], v["virtual_address"] + v["input_bytes"])
                           for v in placements.values())
        require(all(a[1] <= b[0] for a, b in zip(intervals, intervals[1:])), "asset symbol overlap")
    rodata = [s for s in elf.sections if s.name == ".flash.rodata"]
    require(len(rodata) == 1 and rodata[0].kind == 1 and rodata[0].flags in (2, 3) and
            drom_range(rodata[0].addr, rodata[0].size), "unique file-backed nonexecuting flash DROM rodata")
    hashes = {name: sha(data) for name, data in raw.items()}
    for name, before in raw.items():
        require(read_local(build, name, MAX_DB if name == "compile_commands.json" else MAX_ARTIFACT) == before,
                "artifact changed during inspect")
    result = {"status": "PASS", "mode": "embedded" if embedded else "baseline",
              "compile": ci, "image": image, "partitions": parts, "flash_rodata_bytes": rodata[0].size,
              "flash_rodata_metadata": {"flags": rodata[0].flags, "kind": rodata[0].kind,
                                        "address": rodata[0].addr},
              "pinned_flash_config": resolved["CONFIG_APP_BUILD_USE_FLASH_SECTIONS"],
              "pinned_drom_range": {"begin": DROM_START, "end_exclusive": DROM_END},
              "placement_interpretation": "immutable generated input; aggregate nonexecuting DROM ELF output and exact image bytes; runtime memory protection NOT ATTESTED",
              "observed_asset_extent_bytes": sum(x["input_bytes"] for x in placements.values()),
              "asset_placements": placements, "entry_address_section_relocations": refs,
              "output_sha256": hashes, "instruction_or_runtime_attestation": "NOT RUN"}
    return result, resolved, raw["partition_table/partition-table.bin"]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--source-commit", required=True)
    ap.add_argument("--output", required=True, type=Path, help="fresh absolute directory outside checkouts")
    args = ap.parse_args()
    require(sys.platform == "linux", "Linux build host required")
    sdk_path = os.environ.get("IDF_PATH")
    require(sdk_path and args.output.is_absolute(), "active SDK and absolute output required")
    sdk = Path(sdk_path).resolve(strict=True)
    out = args.output.parent.resolve(strict=True) / args.output.name
    require(not os.path.lexists(args.output) and separate(ROOT, sdk) and
            separate(out, ROOT) and separate(out, sdk), "fresh output outside source/SDK")
    source_id = verify_checkout(ROOT, args.source_commit)
    sdk_id = verify_checkout(sdk, CANDIDATE)
    require(sdk_id["tree"] == SDK_TREE, "pinned SDK tree")
    out.mkdir(exist_ok=False)
    receipt = prepare(ASSETS, out / "generated")
    generated = out / "generated/first/assets.cpp"
    members = {name: (generated.parent / (name + ".gz")).read_bytes() for name in PINNED}
    raw = read_pinned(ASSETS)
    for name, member in members.items():
        validate_member(raw[name], member)
    results, configs, partitions = {}, [], []
    env = dict(os.environ, IDF_COMPONENT_MANAGER="0", PYTHONDONTWRITEBYTECODE="1")
    for mode in ("baseline", "embedded"):
        parent = out / mode
        parent.mkdir(exist_ok=False)
        build = parent / "esp32"
        args = [sys.executable, str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(Q),
                "-B", str(build), "-DLUMA_BUILD_MODE=web-ui-asset-qualification", "-DIDF_TARGET=esp32",
                "-DSDKCONFIG=" + str(build / "sdkconfig"), "-DLUMA_WEB_ASSET_MODE=" + mode]
        if mode == "embedded":
            args.append("-DLUMA_WEB_ASSET_CPP=" + str(generated))
        print("Isolated compile/link:", args + ["build"], flush=True)
        subprocess.run(args + ["build"], env=env, check=True)
        result, resolved, partition = inspect(build, sdk, generated, members, mode == "embedded")
        results[mode] = result
        configs.append(resolved)
        partitions.append(partition)
        (parent / "asset-link-receipt.json").write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    require(configs[0] == configs[1] and partitions[0] == partitions[1], "paired configs/partitions differ")
    require(results["baseline"]["compile"]["compiler_sha256"] ==
            results["embedded"]["compile"]["compiler_sha256"], "paired compiler identities differ")
    require(results["embedded"]["observed_asset_extent_bytes"] == receipt["gzip_total_bytes"],
            "embedded extent total")
    require(read_pinned(ASSETS) == raw and sha(generated.read_bytes()) == receipt["generator_cpp_sha256"] and
            all((generated.parent / (name + ".gz")).read_bytes() == member for name, member in members.items()),
            "generated/source bytes changed")
    require(verify_checkout(ROOT, source_id["commit"]) == source_id and
            verify_checkout(sdk, CANDIDATE) == sdk_id, "checkout changed")
    a, b = results["baseline"], results["embedded"]
    combined = {"schema": 1, "status": "PASS", "kind": "ISOLATED_MOCK_ASSET_COMPILE_LINK_SIZE_ONLY",
                "source_checkout": source_id, "sdk_checkout": sdk_id, "paired_config_and_partitions_equal": True,
                "generator": receipt, "profiles": results,
                "unsigned_image_delta_bytes": b["image"]["bytes"] - a["image"]["bytes"],
                "flash_rodata_delta_bytes": b["flash_rodata_bytes"] - a["flash_rodata_bytes"],
                "signed_padded_size": "NOT RUN", "resource_admission": "NOT RUN",
                "recovery_bundle": "NOT INCLUDED", "a11_acceptance": "NOT RUN",
                "native_runtime": "NOT RUN", "server_and_network": "NOT RUN", "physical": "NOT RUN",
                "product": "NOT RUN", "flash_authorized": False}
    (out / "receipt.json").write_text(json.dumps(combined, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({"status": "PASS", "receipt": str(out / "receipt.json"),
                      "unsigned_image_delta_bytes": combined["unsigned_image_delta_bytes"],
                      "flash_rodata_delta_bytes": combined["flash_rodata_delta_bytes"]}), flush=True)


if __name__ == "__main__":
    try:
        main()
    except (Rejected, OSError, ValueError, KeyError, TypeError, UnicodeError,
            struct.error, subprocess.SubprocessError) as exc:
        print(f"asset witness rejected: {exc}", file=sys.stderr)
        sys.exit(1)

