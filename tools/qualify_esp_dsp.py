#!/usr/bin/env python3
"""Compile/link an isolated ESP-DSP qualification witness; never run or flash it."""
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
                                 config_values, expand_sdk_response, verify_elf,
                                 verify_image, verify_partitions)
sys.path.insert(0, str(ROOT / "tools/architecture_guard"))
from native_symbols import NativeELF


DSP_COMMIT = "a53a0756833c045311ea1d79a2badf495cdfde4c"
DSP_TREE = "f68540c0dfc7b312e8b750b3e1916b7634e6268a"
DSP_TAG_OBJECT = "7a0f3edf86dd530f7a7f42a4b54eb04a0cd57384"
SDK_TREE = "798452144f9675ca32cd3700eac2f0b961da279a"
PROJECT = "luma_esp_dsp_qualification_not_product"
PROJECT_PATH = "qualification/esp-dsp"
MAIN_SOURCE = PROJECT_PATH + "/main/dsp_qualification.cpp"
OWNER_SOURCE = PROJECT_PATH + "/main/dsp_owner_link_qualification.cpp"
OWNER_HEADER = "firmware/main/esp_dsp_table_owner.hpp"
OWNER_RESULT_HEADER = "firmware/components/contracts/include/luma/contracts/result.hpp"
BRIDGE_HEADER = PROJECT_PATH + "/owner_workspace_bridge.hpp"
BRIDGE_DEPENDENCIES = (BRIDGE_HEADER,
                       "firmware/components/audio_dsp/include/luma/audio_dsp/reference_fft.hpp",
                       "firmware/components/audio_dsp/include/luma/audio_dsp/stream_window.hpp",
                       "firmware/components/contracts/include/luma/contracts/audio_block.hpp")
BRIDGE_PROBE = "luma_dsp_bridge_link_probe"
BRIDGE_LAYOUT = "luma_dsp_bridge_target_layout"
RESIDENT_HEADER = PROJECT_PATH + "/caller_workspace_storage.hpp"
RESIDENT_PROBE = "luma_dsp_resident_bridge_link_probe"
RESIDENT_LAYOUT = "luma_dsp_resident_bridge_target_layout"
RESIDENT_STORAGE = "luma_dsp_resident_bridge_storage"
OWNER_PROBE = "luma_dsp_owner_link_probe"
OWNER_LAYOUT = "luma_dsp_owner_target_layout"
OWNER_STORAGE = "_ZZN4luma3app16EspDspTableOwner8instanceEvE5owner"
OWNER_VENDOR_DATA = {"dsps_fft_w_table_sc16": 4, "dsps_fft_w_table_sc16_size": 4,
                     "dsps_fft2r_sc16_initialized": 1, "dsps_fft2r_sc16_mem_allocated": 1}
OWNER_VENDOR_FUNCTIONS = ("dsps_fft2r_init_sc16", "dsps_fft2r_deinit_sc16",
                          "dsps_fft2r_sc16_ae32_", "dsps_bit_rev_sc16_ansi")
ANSI = "modules/fft/fixed/dsps_fft2r_sc16_ansi.c"
AE32 = "modules/fft/fixed/dsps_fft2r_sc16_ae32.S"
COMMON = "modules/common/misc/dsps_pwroftwo.cpp"
VENDOR_BLOBS = {
    "CMakeLists.txt": "2d92189d4dacb668637c3d186d05b84e333ebd1c",
    "idf_component.yml": "5082066b420fd416c94295712589210ead08e980",
    "Kconfig": "c11009446ab6286cf5fe769f18f3dceca8ca1156",
    "LICENSE": "d645695673349e3947e8e5ae42332d0ac3164cd7",
    "modules/fft/include/dsps_fft2r.h": "e2e650de6cbc8518a7bfdb83ff0266e0a0776516",
    "modules/fft/include/dsps_fft2r_platform.h": "2eca03fcf4fa8bdf58d6d3fa3d6428f1e1820b59",
    ANSI: "2f5897f52935ab739fd43d66b5e46b898120a177",
    AE32: "da403b1dac4e3b5e85947a599482a24f575a5053",
    COMMON: "540f0281519fbe6ebe86c77902b27d6410c21821",
}
LINK_SYMBOLS = {
    "dsps_fft2r_init_sc16": ANSI,
    "dsps_gen_w_r2_sc16": ANSI,
    "dsps_fft2r_deinit_sc16": ANSI,
    "dsps_fft2r_sc16_ansi_": ANSI,
    "dsps_fft2r_sc16_ae32_": AE32,
    "dsps_bit_rev_sc16_ansi": ANSI,
}
MAX_DB = 128 * 1024 * 1024
MAX_ARTIFACT = 64 * 1024 * 1024
MAX_STACK_USAGE = 1024 * 1024


def separate(a, b):
    return not a.is_relative_to(b) and not b.is_relative_to(a)


def check_paths(root, sdk, dsp, out):
    require(dsp.name == "esp-dsp" and dsp.is_dir() and sdk.is_dir(),
            "existing ESP-DSP checkout directory named esp-dsp required")
    require(separate(root, sdk) and separate(root, dsp) and separate(sdk, dsp),
            "qualification inputs must be separate checkouts")
    require(out.is_absolute() and out.name == "esp32" and not os.path.lexists(out) and
            all(separate(out, p) for p in (root, sdk, dsp)),
            "fresh absolute esp32 output directory outside all checkouts required")
    require(out.parent.is_dir(), "output parent must already exist")


def vendor_identity(dsp):
    identity = verify_checkout(dsp, DSP_COMMIT)
    require(identity["tree"] == DSP_TREE, "ESP-DSP pinned tree mismatch")
    # The upstream component enumerates source/include paths. Ignore nothing
    # in the external checkout: ignored extra headers could shadow originals.
    require(not git_text(dsp, "status", "--porcelain", "--untracked-files=all", "--ignored"),
            "ESP-DSP checkout contains ignored/untracked or changed files")
    observations = {}
    for rel, blob in VENDOR_BLOBS.items():
        raw = read_local(dsp, rel, 1024 * 1024)
        require(git_blob(raw) == blob, "ESP-DSP pinned file mismatch: " + rel)
        observations[rel] = {"git_blob": blob, "sha256": sha(raw)}
    return {**identity, "upstream_annotated_tag_object": DSP_TAG_OBJECT,
            "selected_inputs": observations}


def check_config(raw):
    c = config_values(raw)
    for key, value in {
        "CONFIG_IDF_TARGET": '"esp32"', "CONFIG_IDF_TARGET_ESP32": "y",
        "CONFIG_ESPTOOLPY_FLASHSIZE_4MB": "y", "CONFIG_COMPILER_OPTIMIZATION_SIZE": "y",
        "CONFIG_LIBC_PICOLIBC": "y", "CONFIG_DSP_OPTIMIZED": "y",
        "CONFIG_DSP_MAX_FFT_SIZE_512": "y", "CONFIG_DSP_MAX_FFT_SIZE": "512",
        "CONFIG_PARTITION_TABLE_CUSTOM": "y", "CONFIG_PARTITION_TABLE_MD5": "y",
        "CONFIG_PARTITION_TABLE_CUSTOM_FILENAME": '"../../docs/research/DUAL_PARTITIONS_CANDIDATE.csv"',
    }.items():
        require(c.get(key) == value, "DSP config mismatch: " + key)
    for key in ("CONFIG_IDF_TARGET_ESP32C3", "CONFIG_COMPILER_CXX_EXCEPTIONS",
                "CONFIG_COMPILER_CXX_RTTI", "CONFIG_SPIRAM", "CONFIG_ESP_REV_NEW_CHIP_TEST"):
        require(c.get(key, "n") == "n", "DSP config enabled: " + key)
    require(int(c.get("CONFIG_PARTITION_TABLE_OFFSET", "-1"), 0) == 0xe000 and
            int(c.get("CONFIG_ESP_MAIN_TASK_STACK_SIZE", "-1"), 0) == 8192,
            "DSP qualification config bounds")
    low = int(c.get("CONFIG_ESP32_REV_MIN_FULL", "-1"), 0)
    high = int(c.get("CONFIG_ESP_REV_MAX_FULL", "-1"), 0)
    require(low == 300 and int(c.get("CONFIG_ESP_REV_MIN_FULL", "-1"), 0) == low and
            301 <= high <= 65535, "DSP revision scope")
    return low, high


def object_rel(build, cwd, argv, name, owner):
    require(argv.count("-o") == 1 and argv.index("-o") + 1 < len(argv), "DSP compile output")
    output = cwd / argv[argv.index("-o") + 1]
    resolved = output.resolve(strict=True)
    require(resolved.is_relative_to(build) and resolved.is_file(), "DSP object outside build")
    rel = resolved.relative_to(build).as_posix()
    require(rel.startswith(f"esp-idf/{owner}/CMakeFiles/") and rel.endswith("/" + name + ".obj"),
            "DSP object owner/name")
    return rel


def inspect_compile_db(raw, root, sdk, dsp, build, table_owner_link=False, typed_bridge_link=False,
                       resident_bridge_link=False):
    require(sum((table_owner_link, typed_bridge_link, resident_bridge_link)) <= 1, "DSP qualification modes are exclusive")
    owner_enabled = table_owner_link or typed_bridge_link or resident_bridge_link
    expected = {root / MAIN_SOURCE: ("main", "g++"), dsp / ANSI: ("esp-dsp", "gcc"),
                dsp / AE32: ("esp-dsp", "gcc"), dsp / COMMON: ("esp-dsp", "g++")}
    first_party = {root / MAIN_SOURCE}
    if owner_enabled:
        first_party.add(root / OWNER_SOURCE)
        expected[root / OWNER_SOURCE] = ("main", "g++")
    found, hashes, compilers = {}, {}, {}
    rows = strict_json(raw)
    require(isinstance(rows, list) and rows, "DSP compile DB shape")
    vendor_rows = 0
    for row in rows:
        cwd = Path(row["directory"]).resolve(strict=True)
        src = (cwd / row["file"]).resolve(strict=True)
        if src.is_relative_to(dsp):
            vendor_rows += 1
        elif src.is_relative_to(root):
            require(src in first_party, "unexpected first-party DSP TU")
        else:
            require(src.is_relative_to(sdk) or src.is_relative_to(build), "unexpected external DSP compile source")
        if src not in expected:
            continue
        require(src not in found and cwd == build, "duplicate DSP source or wrong working directory")
        owner, suffix = expected[src]
        argv = row.get("arguments") or shlex.split(row["command"])
        require(isinstance(argv, list) and argv and all(isinstance(a, str) for a in argv), "DSP compile arguments")
        compiler = Path(argv[0])
        accepted = ("xtensa-esp32-elf-g++", "xtensa-esp32-elf-c++") if suffix == "g++" else ("xtensa-esp32-elf-gcc",)
        require(compiler.is_absolute() and compiler.name in accepted, "DSP compiler identity")
        actual = compiler.resolve(strict=True)
        require(actual.is_file() and 0 < actual.stat().st_size <= 64 * 1024 * 1024, "DSP compiler size")
        compilers[str(actual)] = sha(actual.read_bytes())
        if owner == "main":
            argv = expand_sdk_response(argv, cwd, build, ("cxxflags",), hashes, "DSP compile")
            standards = [a for a in argv if a.startswith("-std=")]
            opts = [a for a in argv if re.fullmatch(r"-O(?:[0-9sgz]|fast)?", a)]
            require(standards and standards[-1] == "-std=c++20" and opts and opts[-1] == "-Os" and
                    {"-fno-exceptions", "-fno-rtti", "-DLUMA_DSP_LINK_QUALIFICATION_ONLY=1"} <= set(argv) and
                    not {"-fexceptions", "-frtti", "-ffast-math", "-Ofast", "-flto", "-flto=auto"}.intersection(argv),
                    "DSP first-party effective flags")
            require(("-DLUMA_DSP_OWNER_LINK_QUALIFICATION=1" in argv) == owner_enabled,
                    "DSP owner-link explicit mode flag mismatch")
            require(("-DLUMA_DSP_BRIDGE_LINK_QUALIFICATION=1" in argv) == (typed_bridge_link or resident_bridge_link),
                    "DSP typed bridge explicit mode flag mismatch")
            resident_define = "-DLUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION"
            require([a for a in argv if a.split("=", 1)[0] == resident_define] ==
                    ([resident_define + "=1"] if resident_bridge_link else []) and
                    "LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION" not in argv and
                    not any(a.startswith("LUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION=") for a in argv) and
                    "-ULUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION" not in argv,
                    "DSP caller storage explicit mode flag mismatch")
            require(argv.count("-fstack-usage") == 1 and "-fno-stack-usage" not in argv,
                    "DSP first-party stack usage flag")
        require(argv.count("-c") == 1 and argv.index("-c") + 1 < len(argv) and
                (cwd / argv[argv.index("-c") + 1]).resolve(strict=True) == src, "DSP compile source argument")
        rel = src.relative_to(root).as_posix() if owner == "main" else src.relative_to(dsp).as_posix()
        found[src] = {"source": rel, "source_sha256": sha(src.read_bytes()),
                      "object": object_rel(build, cwd, argv, src.name, owner)}
        if owner == "main":
            found[src]["stack_usage_flag"] = "-fstack-usage"
    require(set(found) == set(expected), "selected DSP compile rows missing")
    return {"selected_rows": {v["source"]: v for v in found.values()},
            "vendor_compile_db_rows": vendor_rows, "first_party_translation_units": len(first_party),
            "compiler_sha256": compilers, "response_sha256": hashes}


def stack_records(raw, root, build, source_rel, expected_symbol):
    """Parse GCC .su records; a required witness has one exact bounded row.

    This is compiler-reported per-function usage, not call-chain, vendor,
    interrupt, runtime high-water or task-stack admission evidence.
    """
    require(0 < len(raw) <= MAX_STACK_USAGE, "DSP stack usage size")
    contents = raw.decode("utf-8")
    require(contents.endswith("\n") and "\r" not in contents,
            "DSP stack usage record termination")
    records, seen, matches = [], set(), []
    for line in contents[:-1].split("\n"):
        m = re.fullmatch(r"([^\t\x00-\x1f]+?):([0-9]{1,10}):([0-9]{1,10}):"
                         r"([^\t\x00-\x1f]+)\t([0-9]{1,10})\t(static|dynamic(?:,bounded)?)", line)
        require(m is not None, "DSP malformed stack usage record")
        location, row, col, function, count, classification = m.groups()
        row, col, count = int(row), int(col), int(count)
        key = (location, row, col, function)
        require(key not in seen and count <= 0xffffffff, "DSP duplicate/range stack usage record")
        seen.add(key)
        rec = {"source": location, "line": row, "column": col, "function": function,
               "bytes": count, "classification": classification,
               "bounded": classification != "dynamic"}
        records.append(rec)
        if re.search(r"(?<![\w:])" + re.escape(expected_symbol) + r"\(\)(?=$|\s)", function):
            matches.append(rec)
    require(len(matches) == 1, "DSP required stack witness missing/ambiguous: " + expected_symbol)
    named = matches[0]
    # No cloned/renamed or alternate-overload row can satisfy a witness.
    ret = r"void" if expected_symbol == "app_main" else r"(?:std::uint32_t|uint32_t|unsigned int|unsigned long|long unsigned int)"
    require(re.fullmatch(ret + r" " + re.escape(expected_symbol) + r"\(\)(?: noexcept)?", named["function"]) is not None,
            "DSP required stack witness signature: " + expected_symbol)
    loc = (build / named["source"]).resolve(strict=True)
    expected = (root / source_rel).resolve(strict=True)
    lines = expected.read_text(encoding="utf-8").splitlines()
    require(loc == expected and 0 < named["line"] <= len(lines) and named["column"] > 0 and
            re.search(r"\b" + re.escape(expected_symbol) + r"\s*\(", lines[named["line"] - 1]) is not None,
            "DSP required stack witness source location: " + expected_symbol)
    require(named["bounded"], "DSP unbounded required stack witness: " + expected_symbol)
    return {"raw_sha256": sha(raw), "raw_utf8": contents, "record_count": len(records),
            "records": records, "required_witness": {"symbol": expected_symbol, **named},
            "other_unbounded_records": sum(not row["bounded"] for row in records)}


def inspect_stack_usage(root, build, compile_info, raw, table_owner_link=False, typed_bridge_link=False,
                        resident_bridge_link=False):
    require(sum((table_owner_link, typed_bridge_link, resident_bridge_link)) <= 1, "DSP qualification modes are exclusive")
    required = {MAIN_SOURCE: "app_main"}
    if table_owner_link or typed_bridge_link or resident_bridge_link:
        required[OWNER_SOURCE] = RESIDENT_PROBE if resident_bridge_link else BRIDGE_PROBE if typed_bridge_link else OWNER_PROBE
    result = {}
    for rel, symbol in required.items():
        selected = compile_info["selected_rows"][rel]
        require(selected["stack_usage_flag"] == "-fstack-usage", "DSP stack usage compile evidence")
        obj = Path(selected["object"])
        require(obj.name == Path(rel).name + ".obj" and obj.suffix == ".obj", "DSP stack usage object owner")
        artifact = obj.with_suffix(".su").as_posix()
        require(artifact not in raw, "DSP duplicate stack usage artifact")
        data = read_local(build, artifact, MAX_STACK_USAGE)
        raw[artifact] = data
        result[rel] = {"object": obj.as_posix(), "artifact": artifact,
                       **stack_records(data, root, build, rel, symbol)}
    return {"scope": "COMPILER_REPORTED_FIRST_PARTY_PER_FUNCTION_ONLY", "translation_units": result,
            "call_chain_peak": "NOT ATTESTED", "vendor_stack": "NOT ATTESTED",
            "runtime_high_water_and_task_admission": "NOT RUN"}


def linked_function(elf, name):
    # Upstream AE32 .S declares STT_FUNC but lacks a .size directive. A zero
    # symbol size is accepted only for that one named assembly function, and
    # still requires its entry and one byte to be file-backed executable code.
    matches = [s for s in elf.symbols if s.name == name]
    require(len(matches) == 1, "DSP unique linked symbol: " + name)
    sym = matches[0]
    require(sym.binding == 1 and sym.kind == 2 and 0 < sym.section < len(elf.sections) and
            (sym.size > 0 or name == "dsps_fft2r_sc16_ae32_"), "DSP executable symbol: " + name)
    width = max(1, sym.size)
    sec = elf.sections[sym.section]
    require(sec.kind == 1 and sec.flags & 6 == 6 and sec.addr <= sym.value and
            sym.value + width <= sec.addr + sec.size and
            any(addr <= sym.value and sym.value + width <= addr + size and
                off + sym.value - addr == sec.offset + sym.value - sec.addr
                for off, addr, size in elf.loads), "DSP linked executable range: " + name)
    return sym


def map_member(text, sym, archive, member, build):
    marker = "Linker script and memory map"
    require(text.count(marker) == 1, "DSP final GNU map marker")
    active = text.split(marker, 1)[1].split("Cross Reference Table", 1)[0]
    expected = (f"{archive}({member})", f"{build.as_posix()}/{archive}({member})")
    # GNU maps may place a long input section on its own line. Match only
    # explicit nonzero owned input spans in the active map, not LOAD mentions.
    pattern = re.compile(r"(?m)^[ \t]+(\.(?:text|iram)[^\s]*)(?:[ \t]+|[ \t]*\r?\n[ \t]+)"
                         r"(0x[0-9a-fA-F]+)[ \t]+(0x[0-9a-fA-F]+)[ \t]+([^\r\n]+?)[ \t]*$")
    found = []
    for m in pattern.finditer(active):
        section, address, size, owner = m.groups()
        address, size = int(address, 16), int(size, 16)
        if owner in expected and size and address <= sym.value and sym.value + max(1, sym.size) <= address + size:
            found.append({"section": section, "member": member, "archive": archive,
                          "symbol_address": sym.value, "symbol_bytes": sym.size,
                          "map_input_bytes": size})
    require(len(found) == 1, "DSP exact map member/range: " + sym.name)
    return found[0]


def pointer_witness(obj, main, names=LINK_SYMBOLS):
    seen = {}
    literal = {i for i, s in enumerate(obj.sections) if s.name == ".literal.app_main"}
    require(len(literal) <= 1, "DSP entry literal ambiguity")
    for name in names:
        indices = [i for i, s in enumerate(obj.symbols) if s.name == name]
        require(len(indices) == 1 and obj.symbols[indices[0]].binding == 1 and
                obj.symbols[indices[0]].section == 0, "DSP direct undefined witness: " + name)
        rows = []
        for r in obj.relocations:
            if r.symbol != indices[0] or not r.kind:
                continue
            if r.section in literal:
                require(any(x.kind and x.section == main.section and obj.symbols[x.symbol].section == r.section
                            for x in obj.relocations), "DSP literal lacks code section reference")
            elif r.section != main.section:
                continue
            rows.append({"section": obj.sections[r.section].name, "offset": r.offset, "type": r.kind})
        require(rows, "DSP entry pointer relocation missing: " + name)
        seen[name] = rows
    return seen


def object_symbol(elf, name, size, linked, bindings=(1,), writable=None):
    matches = [sym for sym in elf.symbols if sym.name == name]
    require(len(matches) == 1, "unique DSP data symbol: " + name)
    sym = matches[0]
    require(sym.kind == 1 and sym.binding in bindings and sym.size == size and
            0 < sym.section < len(elf.sections), "DSP data symbol type/size/owner: " + name)
    sec = elf.sections[sym.section]
    offset = sym.value - sec.addr if linked else sym.value
    require(sec.kind in (1, 8) and sec.flags & 2 and 0 <= offset <= sec.size - size and
            (writable is None or bool(sec.flags & 1) == writable),
            f"DSP data section range/flags: {name} linked={linked} section={sec.name} "
            f"kind={sec.kind} flags={sec.flags:#x} offset={offset:#x} size={sec.size:#x}")
    return sym, sec, offset


def map_data_member(text, sym, archive, member, build):
    marker = "Linker script and memory map"
    require(text.count(marker) == 1, "DSP final GNU map marker")
    active = text.split(marker, 1)[1].split("Cross Reference Table", 1)[0]
    expected = (f"{archive}({member})", f"{build.as_posix()}/{archive}({member})")
    pattern = re.compile(r"(?m)^[ \t]+(\.(?:bss|data|dram|rodata|sdata|sbss)[^\s]*)(?:[ \t]+|[ \t]*\r?\n[ \t]+)"
                         r"(0x[0-9a-fA-F]+)[ \t]+(0x[0-9a-fA-F]+)[ \t]+([^\r\n]+?)[ \t]*$")
    rows = []
    for match in pattern.finditer(active):
        section, address, size, owner = match.groups()
        address, size = int(address, 16), int(size, 16)
        if owner in expected and size and address <= sym.value and sym.value+sym.size <= address+size:
            rows.append({"section": section, "member": member, "archive": archive,
                         "symbol_address": sym.value, "symbol_bytes": sym.size, "map_input_bytes": size})
    require(len(rows) == 1, "DSP data exact map member/range: " + sym.name)
    return rows[0]


def owner_layout(raw, elf, linked):
    # ESP32's pinned linker script merges const input, preinit/ctor tables
    # and other input sections into .flash.rodata. Output SHF_WRITE alone
    # cannot attest the original input's flags. Insist on read-only input,
    # exact final output section and identical file-backed bytes; map below
    # ties that output range back to the exact read-only input/member.
    sym, sec, off = object_symbol(elf, OWNER_LAYOUT, 28, linked, writable=None if linked else False)
    require(sec.name == ".flash.rodata" if linked else sec.name.startswith(".rodata"),
            "DSP layout named read-only input/flash output: " + sec.name)
    require(sec.kind == 1 and not (sec.flags & 4) and sec.offset+off+sym.size <= len(raw),
            "file-backed nonexecutable DSP owner layout")
    values = struct.unpack_from("<7I", raw, sec.offset+off)
    magic, schema, size, alignment, table, workspace, pointer = values
    require(magic == 0x4c44534f and schema == 1 and alignment == 16 and
            1024 <= size <= 1152 and size % alignment == 0 and
            table == 1024 and workspace == 2048 and pointer == 4, "DSP owner layout record")
    return {"magic": magic, "schema": schema, "owner_bytes": size, "owner_alignment": alignment,
            "table_payload_bytes": table, "workspace_candidate_bytes": workspace, "pointer_bytes": pointer}


def bridge_layout(raw, elf, linked, owner_bytes):
    # Same exact read-only input / nonexecuting file-backed flash output
    # contract as the retained owner layout. Output SHF_WRITE may aggregate
    # constructor tables; it is not the input constness witness.
    sym, sec, off = object_symbol(elf, BRIDGE_LAYOUT, 48, linked, writable=None if linked else False)
    require(sec.name == ".flash.rodata" if linked else sec.name.startswith(".rodata"),
            "DSP bridge layout named read-only input/flash output: " + sec.name)
    require(sec.kind == 1 and not (sec.flags & 4) and sec.offset+off+sym.size <= len(raw),
            "file-backed nonexecutable DSP bridge layout")
    values = struct.unpack_from("<12I", raw, sec.offset+off)
    magic, schema, size, alignment, payload, canonical, canonical_align, component, token, resident, pointer, total = values
    require(magic == 0x4c445342 and schema == 1 and alignment == 16 and
            payload == 2048 and payload < size <= payload + 64 and size % alignment == 0 and
            canonical == 2048 and canonical_align in (2, 4, 8, 16) and component == 4 and
            token == 4 and resident == owner_bytes and pointer == 4 and
            total == size + canonical + resident, "DSP typed bridge layout record")
    return {"magic": magic, "schema": schema, "bridge_bytes": size, "bridge_alignment": alignment,
            "flat_payload_bytes": payload, "canonical_workspace_bytes": canonical,
            "canonical_workspace_alignment": canonical_align, "canonical_component_bytes": component,
            "token_bytes": token, "owner_bytes": resident, "pointer_bytes": pointer,
            "sum_of_compiled_object_extents_bytes": total}


def resident_layout(raw, elf, linked, bridge):
    sym, sec, off = object_symbol(elf, RESIDENT_LAYOUT, 60, linked, writable=None if linked else False)
    require(sec.name == ".flash.rodata" if linked else sec.name.startswith(".rodata"),
            "DSP caller storage layout named read-only input/flash output")
    require(sec.kind == 1 and not (sec.flags & 4) and sec.offset+off+sym.size <= len(raw),
            "file-backed nonexecutable DSP caller storage layout")
    values = struct.unpack_from("<15I", raw, sec.offset+off)
    (magic, schema, size, alignment, bridge_offset, bridge_bytes, canonical_offset, canonical_bytes,
     busy_offset, busy_bytes, owner_bytes, pointer_bytes, total, payload, padding) = values
    require(magic == 0x4c445352 and schema == 1 and alignment == bridge["bridge_alignment"] == 16 and
            bridge_offset == 0 and bridge_bytes == bridge["bridge_bytes"] and canonical_offset == bridge_bytes and
            canonical_bytes == bridge["canonical_workspace_bytes"] and busy_offset == bridge_bytes+canonical_bytes and
            busy_bytes == 1 and padding == (-(busy_offset+busy_bytes)) % alignment and
            size == busy_offset+busy_bytes+padding and owner_bytes == bridge["owner_bytes"] and pointer_bytes == 4 and
            total == size+owner_bytes and payload == bridge_bytes+canonical_bytes,
            "DSP caller storage exact offset/extent record")
    return {"magic": magic, "schema": schema, "storage_bytes": size, "storage_alignment": alignment,
            "bridge_offset": bridge_offset, "bridge_bytes": bridge_bytes, "canonical_offset": canonical_offset,
            "canonical_bytes": canonical_bytes, "busy_offset": busy_offset, "busy_bytes": busy_bytes,
            "tail_padding_bytes": padding, "owner_bytes": owner_bytes, "pointer_bytes": pointer_bytes,
            "bridge_plus_canonical_object_extents_bytes": payload,
            "sum_of_resident_compiled_object_extents_bytes": total}


def caller_storage_symbol(elf, size, linked):
    sym, sec, off = object_symbol(elf, RESIDENT_STORAGE, size, linked, writable=True)
    require(sec.kind == 8 and not (sec.flags & 4) and sym.value % 16 == 0 and
            (sec.name == ".dram0.bss" if linked else sec.name == ".bss."+RESIDENT_STORAGE and off == 0 and sec.size == size),
            "DSP exact aligned zero-initialized caller storage extent")
    return sym, sec


def caller_storage_reference(obj, probe, storage):
    literal = {i for i, sec in enumerate(obj.sections) if sec.name == ".literal."+RESIDENT_PROBE}
    require(len(literal) <= 1, "DSP caller storage probe literal ambiguity")
    # The same-TU linker may represent the address using the name or its
    # exact offset-zero, full-size section symbol; caller_storage_symbol has
    # already established that no other object extent shares that section.
    # This is section-level association evidence, not an instruction/addend
    # audit or proof of a runtime reference value.
    ids = {i for i, sym in enumerate(obj.symbols) if sym.name == RESIDENT_STORAGE or
           (sym.kind == 3 and sym.section == storage.section and sym.value == 0)}
    rows = []
    for r in obj.relocations:
        if r.symbol not in ids or not r.kind:
            continue
        if r.section in literal:
            require(any(x.kind and x.section == probe.section and obj.symbols[x.symbol].section == r.section
                        for x in obj.relocations), "DSP caller storage probe literal lacks code reference")
        elif r.section != probe.section:
            continue
        rows.append({"section": obj.sections[r.section].name, "offset": r.offset, "type": r.kind})
    require(rows, "DSP caller storage probe section relocation")
    return rows


def owner_dependencies(root, dsp, build, obj, typed_bridge_link=False, resident_bridge_link=False):
    result = subprocess.run(["ninja", "-C", str(build), "-t", "deps", obj],
                            check=True, capture_output=True, text=True, timeout=120)
    require(result.stdout and len(result.stdout) <= 1024*1024 and not result.stderr,
            "DSP owner selected ninja dependency evidence")
    dependencies = [Path(row.strip()) for row in result.stdout.splitlines() if row.startswith("    ")]
    resolved = [(build / path).resolve(strict=True) for path in dependencies]
    headers = (OWNER_HEADER, OWNER_RESULT_HEADER, *BRIDGE_DEPENDENCIES) if typed_bridge_link or resident_bridge_link else (OWNER_HEADER, OWNER_RESULT_HEADER)
    if resident_bridge_link:
        headers = (*headers, RESIDENT_HEADER)
    required = {*(root / header for header in headers),
                dsp / "modules/fft/include/dsps_fft2r.h"}
    require(all(resolved.count(path) == 1 for path in required), "DSP owner exact header dependencies")
    observed = {}
    for rel in headers:
        raw = read_local(root, rel, 1024*1024)
        blob = git_text(root, "rev-parse", "HEAD:" + rel)
        require(git_blob(raw) == blob, "DSP owner selected dependency blob")
        observed[rel] = {"git_blob": blob, "sha256": sha(raw)}
    return {"selected_first_party_headers": observed, "selected_ninja_deps_sha256": sha(result.stdout.encode("utf-8")),
            "selected_dependency_count": len(resolved)}


def inspect_owner_link(root, dsp, build, raw, objects, entry_obj, entry, linked, map_text,
                       typed_bridge_link=False, resident_bridge_link=False):
    obj_raw = raw[objects[OWNER_SOURCE]]
    exe_raw = raw[PROJECT + ".elf"]
    obj = NativeELF(obj_raw, 1)
    probe_name = RESIDENT_PROBE if resident_bridge_link else BRIDGE_PROBE if typed_bridge_link else OWNER_PROBE
    excluded_probes = {OWNER_PROBE, BRIDGE_PROBE, RESIDENT_PROBE} - {probe_name}
    probe = obj.function(probe_name)
    require(not any(s.name in excluded_probes for s in obj.symbols) and
            not any(s.name in excluded_probes for s in linked.symbols), "DSP absent alternate mode probe")
    owner_layout_obj = owner_layout(obj_raw, obj, False)
    require(owner_layout(exe_raw, linked, True) == owner_layout_obj, "DSP owner linked layout mismatch")
    main_archive = "esp-idf/main/libmain.a"
    member = Path(OWNER_SOURCE).name + ".obj"
    owner_size = owner_layout_obj["owner_bytes"]
    object_symbol(obj, OWNER_STORAGE, owner_size, False, bindings=(1, 2, 10), writable=True)
    resident, _, _ = object_symbol(linked, OWNER_STORAGE, owner_size, True, bindings=(1, 2, 10), writable=True)
    require(resident.value % 16 == 0, "ESP-DSP owner linked storage alignment")
    _, layout_input, _ = object_symbol(obj, OWNER_LAYOUT, 28, False, writable=False)
    layout_sym, layout_output, _ = object_symbol(linked, OWNER_LAYOUT, 28, True)
    layout_map = map_data_member(map_text, layout_sym, main_archive, member, build)
    require(layout_map["section"] == layout_input.name, "DSP layout exact read-only input map section")
    layout_map.update({"input_section_flags": layout_input.flags, "output_section": layout_output.name,
                       "output_section_flags": layout_output.flags})
    bridge_record = {}
    if typed_bridge_link or resident_bridge_link:
        actual_layout = bridge_layout(obj_raw, obj, False, owner_size)
        require(bridge_layout(exe_raw, linked, True, owner_size) == actual_layout,
                "DSP bridge linked layout mismatch")
        _, bridge_input, _ = object_symbol(obj, BRIDGE_LAYOUT, 48, False, writable=False)
        bridge_sym, bridge_output, _ = object_symbol(linked, BRIDGE_LAYOUT, 48, True)
        bridge_map = map_data_member(map_text, bridge_sym, main_archive, member, build)
        require(bridge_map["section"] == bridge_input.name, "DSP bridge exact read-only input map section")
        bridge_map.update({"input_section_flags": bridge_input.flags, "output_section": bridge_output.name,
                           "output_section_flags": bridge_output.flags})
        bridge_record = {"bridge_layout": actual_layout, "bridge_layout_record_linked": bridge_map,
                         "compiled_object_extents_not_stack_or_peak_ram": True}
    else:
        require(not any(s.name == BRIDGE_LAYOUT for s in obj.symbols) and
                not any(s.name == BRIDGE_LAYOUT for s in linked.symbols), "DSP bridge layout in owner-only mode")
    resident_record = {}
    if resident_bridge_link:
        actual_resident = resident_layout(obj_raw, obj, False, actual_layout)
        require(resident_layout(exe_raw, linked, True, actual_layout) == actual_resident,
                "DSP caller storage linked layout mismatch")
        storage_input, storage_input_section = caller_storage_symbol(obj, actual_resident["storage_bytes"], False)
        storage, storage_output_section = caller_storage_symbol(linked, actual_resident["storage_bytes"], True)
        require(storage.value+storage.size <= resident.value or resident.value+resident.size <= storage.value,
                "DSP caller storage overlaps owner")
        storage_map = map_data_member(map_text, storage, main_archive, member, build)
        require(storage_map["section"] == storage_input_section.name and storage_map["map_input_bytes"] == storage.size,
                "DSP exact caller storage input map section/extent")
        storage_map.update({"input_section_flags": storage_input_section.flags,
                            "output_section": storage_output_section.name, "output_section_flags": storage_output_section.flags})
        _, resident_input, _ = object_symbol(obj, RESIDENT_LAYOUT, 60, False, writable=False)
        resident_layout_sym, resident_output, _ = object_symbol(linked, RESIDENT_LAYOUT, 60, True)
        resident_map = map_data_member(map_text, resident_layout_sym, main_archive, member, build)
        require(resident_map["section"] == resident_input.name, "DSP exact caller layout input map section")
        resident_map.update({"input_section_flags": resident_input.flags, "output_section": resident_output.name,
                             "output_section_flags": resident_output.flags})
        resident_record = {"caller_storage_layout": actual_resident, "caller_storage_layout_record_linked": resident_map,
                           "caller_storage_bss_linked": storage_map,
                           "caller_storage_probe_section_relocations": caller_storage_reference(obj, probe, storage_input),
                           "caller_storage_probe_reference_scope": "SECTION_LEVEL_ONLY_NOT_INSTRUCTION_OR_ADDEND_ATTESTATION",
                           "system_resource_admission": "NOT RUN", "total_peak_ram_or_stack": "NOT ATTESTED"}
    else:
        require(not any(s.name in {RESIDENT_LAYOUT, RESIDENT_STORAGE} for s in obj.symbols+linked.symbols),
                "DSP caller storage data in alternate mode")
    vendor_obj = NativeELF(raw[objects[ANSI]], 1)
    vendor_archive = "esp-idf/esp-dsp/libesp-dsp.a"
    vendor_member = Path(ANSI).name + ".obj"
    globals_observed = {}
    for name, width in OWNER_VENDOR_DATA.items():
        object_symbol(vendor_obj, name, width, False, writable=True)
        sym, _, _ = object_symbol(linked, name, width, True, writable=True)
        globals_observed[name] = map_data_member(map_text, sym, vendor_archive, vendor_member, build)
    names = set(OWNER_VENDOR_DATA) | set(OWNER_VENDOR_FUNCTIONS)
    undefined = set(obj.undefined_names())
    require(names <= undefined and not {"malloc", "calloc", "free", "realloc", "memalign", "__cxa_guard_acquire",
                                        "_Znwj", "_Znaj"}.intersection(undefined),
            "DSP owner selected exact vendor references or unexpected direct heap/guard")
    if typed_bridge_link or resident_bridge_link:
        require(undefined - names <= {"memset", "memcpy", "memmove"},
                "DSP bridge unexpected undefined symbol")
    vendor_refs = {}
    for name in sorted(names):
        ids = [idx for idx, sym in enumerate(obj.symbols) if sym.name == name and sym.section == 0 and sym.binding == 1]
        require(len(ids) == 1, "DSP owner direct undefined symbol ambiguity")
        relocs = [{"section": obj.sections[r.section].name, "offset": r.offset, "type": r.kind}
                  for r in obj.relocations if r.symbol == ids[0] and r.kind]
        require(relocs, "DSP owner actual vendor relocation missing: " + name)
        vendor_refs[name] = relocs
    entry_names = ((RESIDENT_PROBE, OWNER_LAYOUT, BRIDGE_LAYOUT, RESIDENT_LAYOUT, RESIDENT_STORAGE) if resident_bridge_link else
                   (BRIDGE_PROBE, OWNER_LAYOUT, BRIDGE_LAYOUT) if typed_bridge_link else (OWNER_PROBE, OWNER_LAYOUT))
    # Owner-only report shape remains unchanged; bridge declares its actual
    # typed entry probe and distinct layout rather than substituting metadata.
    probe_fields = ({"caller_storage_probe_object_bytes": probe.size,
                     "caller_storage_probe_linked": map_member(map_text, linked_function(linked, probe_name),
                                                               main_archive, member, build)} if resident_bridge_link else
                    {"bridge_probe_object_bytes": probe.size,
                     "bridge_probe_linked": map_member(map_text, linked_function(linked, probe_name),
                                                       main_archive, member, build)}
                    if typed_bridge_link else
                    {"owner_probe_object_bytes": probe.size,
                     "owner_probe_linked": map_member(map_text, linked_function(linked, probe_name),
                                                      main_archive, member, build)})
    return {"scope": "NATIVE_COMPILE_LINK_ONLY", "layout": owner_layout_obj, **probe_fields, **bridge_record, **resident_record,
            "layout_record_linked": layout_map,
            "resident_storage_linked": map_data_member(map_text, resident, main_archive, member, build),
            "vendor_globals_linked": globals_observed, "vendor_undefined_relocations": vendor_refs,
            "entry_address_only_witnesses": pointer_witness(entry_obj, entry, entry_names),
            "owner_undefined_symbols": sorted(undefined),
            "owner_dependencies": owner_dependencies(root, dsp, build, objects[OWNER_SOURCE], typed_bridge_link, resident_bridge_link),
            "runtime_call_graph_or_execution": "NOT ATTESTED", "native_owner_task_admission": "NOT RUN"}


def inspect_outputs(root, sdk, dsp, build, table_owner_link=False, typed_bridge_link=False,
                    resident_bridge_link=False):
    require(sum((table_owner_link, typed_bridge_link, resident_bridge_link)) <= 1, "DSP qualification modes are exclusive")
    names = ["compile_commands.json", "sdkconfig", PROJECT + ".elf", PROJECT + ".map",
             PROJECT + ".bin", "partition_table/partition-table.bin"]
    raw = {name: read_local(build, name, MAX_DB if name == "compile_commands.json" else MAX_ARTIFACT)
           for name in names}
    low, high = check_config(raw["sdkconfig"])
    compile_info = inspect_compile_db(raw["compile_commands.json"], root, sdk, dsp, build,
                                      table_owner_link, typed_bridge_link, resident_bridge_link)
    objects = {key: val["object"] for key, val in compile_info["selected_rows"].items()}
    for rel in objects.values():
        raw[rel] = read_local(build, rel, MAX_ARTIFACT)
    stack_usage = inspect_stack_usage(root, build, compile_info, raw, table_owner_link,
                                      typed_bridge_link, resident_bridge_link)
    obj = NativeELF(raw[objects[MAIN_SOURCE]], 1)
    main = obj.function("app_main")
    witness = pointer_witness(obj, main)
    linked = NativeELF(raw[PROJECT + ".elf"], 2)
    map_text = raw[PROJECT + ".map"].decode("utf-8")
    report = {"app_main": map_member(map_text, linked_function(linked, "app_main"),
                                     "esp-idf/main/libmain.a", "dsp_qualification.cpp.obj", build)}
    for name, src in LINK_SYMBOLS.items():
        report[name] = map_member(map_text, linked_function(linked, name),
                                  "esp-idf/esp-dsp/libesp-dsp.a", Path(src).name + ".obj", build)
    image = verify_image(raw[PROJECT + ".bin"], "esp32", low, high, verify_elf(raw[PROJECT + ".elf"], "esp32"))
    part = verify_partitions(raw["partition_table/partition-table.bin"],
                             read_local(root, "docs/research/DUAL_PARTITIONS_CANDIDATE.csv", 1024 * 1024))
    owner_link = (inspect_owner_link(root, dsp, build, raw, objects, obj, main, linked, map_text,
                                     typed_bridge_link, resident_bridge_link)
                  if table_owner_link or typed_bridge_link or resident_bridge_link else None)
    hashes = {name: sha(data) for name, data in raw.items()}
    for name, before in raw.items():
        require(read_local(build, name, MAX_DB if name == "compile_commands.json" else
                           MAX_STACK_USAGE if name.endswith(".su") else MAX_ARTIFACT) == before,
                "DSP build outputs changed during audit")
    return {"compile": compile_info, "linked_symbol_owners": report,
            "first_party_stack_usage": stack_usage,
            "entry_pointer_section_relocations": witness, "image": image, "partitions": part,
            "output_sha256": hashes, "caller_workspace_candidate_bytes": 3072,
            "first_party_undefined_symbols": obj.undefined_names(),
            **({"table_owner_link": owner_link} if table_owner_link else {}),
            **({"typed_bridge_link": owner_link} if typed_bridge_link else {}),
            **({"resident_bridge_link": owner_link} if resident_bridge_link else {})}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--esp-dsp", required=True, type=Path, help="existing exact clean checkout named esp-dsp")
    parser.add_argument("--output", required=True, type=Path, help="fresh absolute esp32 build directory")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--table-owner-link", action="store_true", help="explicit isolated AE32 owner function/data link witness")
    modes.add_argument("--typed-bridge-link", action="store_true", help="explicit isolated AE32 typed workspace bridge function/data link witness")
    modes.add_argument("--resident-bridge-link", action="store_true", help="explicit isolated caller-owned resident bridge workspace function/data link witness")
    args = parser.parse_args(argv)
    try:
        require(sys.platform == "linux", "Linux host required (use inside WSL)")
        require(args.output.is_absolute() and args.esp_dsp.is_absolute(), "absolute input/output required")
        os.environ["GIT_OPTIONAL_LOCKS"] = "0"
        os.environ["PYTHONDONTWRITEBYTECODE"] = "1"
        sdk_value = os.environ.get("IDF_PATH")
        require(sdk_value, "active verified SDK required (IDF_PATH)")
        sdk = Path(sdk_value).resolve(strict=True)
        dsp = args.esp_dsp.resolve(strict=True)
        require(not os.path.lexists(args.output), "DSP output already exists")
        out = args.output.parent.resolve(strict=True) / args.output.name
        check_paths(ROOT, sdk, dsp, out)
        require((sdk / "tools/idf.py").is_file() and (sdk / "tools/cmake/project.cmake").is_file(), "SDK files missing")
        source_id, sdk_id = verify_checkout(ROOT, args.source_commit), verify_checkout(sdk, CANDIDATE)
        require(sdk_id["tree"] == SDK_TREE, "SDK pinned tree mismatch")
        dsp_id = vendor_identity(dsp)
        out.mkdir(exist_ok=False)
        command = [sys.executable, str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(ROOT / PROJECT_PATH),
                   "-B", str(out), "-DLUMA_BUILD_MODE=esp-dsp-qualification", "-DIDF_TARGET=esp32",
                   "-DLUMA_ESP_DSP_SOURCE=" + str(dsp), "-DSDKCONFIG=" + str(out / "sdkconfig"), "build"]
        if args.table_owner_link or args.typed_bridge_link or args.resident_bridge_link:
            command.insert(-1, "-DLUMA_DSP_OWNER_LINK_QUALIFICATION=ON")
        if args.typed_bridge_link or args.resident_bridge_link:
            command.insert(-1, "-DLUMA_DSP_BRIDGE_LINK_QUALIFICATION=ON")
        if args.resident_bridge_link:
            command.insert(-1, "-DLUMA_DSP_RESIDENT_BRIDGE_LINK_QUALIFICATION=ON")
        env = dict(os.environ, IDF_COMPONENT_MANAGER="0", PYTHONDONTWRITEBYTECODE="1")
        print("ESP-DSP non-product compile/link, no managed component downloads or flash", flush=True)
        print(command, flush=True)
        result = subprocess.run(command, check=False, env=env).returncode
        if result:
            return result
        report = inspect_outputs(ROOT, sdk, dsp, out, args.table_owner_link,
                                 args.typed_bridge_link, args.resident_bridge_link)
        require(verify_checkout(ROOT, args.source_commit) == source_id and verify_checkout(sdk, CANDIDATE) == sdk_id and
                vendor_identity(dsp) == dsp_id, "checkout changed during DSP qualification")
        kind = ("esp-dsp-caller-storage-bridge-qualification-compile-link-only" if args.resident_bridge_link else
                "esp-dsp-typed-workspace-bridge-qualification-compile-link-only" if args.typed_bridge_link else
                "esp-dsp-table-owner-qualification-compile-link-only" if args.table_owner_link else
                "esp-dsp-qualification-compile-link-only")
        receipt = {"schema": 1, "kind": kind, "status": "PASS", "target": "esp32",
                   "source_checkout": source_id, "sdk_checkout": sdk_id, "dsp_checkout": dsp_id,
                   "managed_component_manager": "disabled", **report,
                   "vendor_runtime_global_state_allocation_numeric_scaling": "NOT RUN",
                   "actual_backend_execution": "NOT RUN", "product_composition": "NOT RUN",
                   "hardware_performance": "NOT RUN", "license_release_approval": "NOT RUN",
                   "elf_bin_content_equivalence": "NOT ATTESTED", "physical": "NOT RUN", "flash_authorized": False}
        with (out / "esp_dsp_qualification.json").open("x", encoding="utf-8") as stream:
            json.dump(receipt, stream, indent=2, sort_keys=True)
            stream.write("\n")
        print(json.dumps({"status": "PASS", "receipt": str(out / "esp_dsp_qualification.json"),
                          "runtime": "NOT RUN", "physical": "NOT RUN"}), flush=True)
        return 0
    except (Rejected, OSError, ValueError, KeyError, TypeError, AttributeError, UnicodeError,
            struct.error, subprocess.SubprocessError) as exc:
        print(f"ESP-DSP qualification rejected: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
