#!/usr/bin/env python3
"""EV169 isolated prepared renderer ELF objects; compile only, never link/run."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import sys

PINNED = "ff74e45ba923ab0a903393dc6965488d53074910"
PINNED_TREE = "bb69062e3652f5d9a234c71e1473a26b86ccecc3"
SDK = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
SDK_TREE = "798452144f9675ca32cd3700eac2f0b961da279a"
COMPILER_SHA256 = "f556eb8b42ff8c0bb748243afa391a216b3482b7d3724e5c2aa6870952b76b74"
PREFIX = "firmware/components/"
OCEAN_HEADER = "qualification/ocean-dynamics/ocean_dynamics.hpp"
OCEAN_SHA256 = "507c4083c0b885e84aa284484ef221bc92661c154eb14bb0fccd440340eb2579"
COMMON = {
    PREFIX + "contracts/include/luma/contracts/geometry.hpp": "9ead96c9fbafaf09bb4fdeac6f1aae0f7f7e3826",
    PREFIX + "contracts/include/luma/contracts/light_patch.hpp": "25c56c97228447fc5ecd94cc3ee320227dc87784",
    PREFIX + "contracts/include/luma/contracts/result.hpp": "9f49cf39b339c8a5619c70e9ab16ff29b3680f09",
    PREFIX + "domain/include/luma/domain/linear_color.hpp": "aea4661b664ed5b7e2815f460735429603368f7b",
    PREFIX + "domain/include/luma/domain/palette.hpp": "156b856942e46106aff063272574aff037d31f22",
    PREFIX + "domain/include/luma/domain/strip_mapping.hpp": "7e208cc8fe54f76fa51be3e3f62605f8c1110165",
}
DEPENDENCIES = {
    "basic": {
        **COMMON,
        PREFIX + "effects/include/luma/effects/basic_effects.hpp": "65dce77cf5a3148384e5a440c1efb3a7fa5ad547",
        PREFIX + "effects/include/luma/effects/registry.hpp": "58f3f15710c5deb72340c7ef9232d04f6ef5830f",
    },
    "ocean": {**COMMON, OCEAN_HEADER: "e81f6dca091f238045ab6590ecb4de76207bd81c"},
}
PROFILE_NUMBERS = {"basic": 1, "ocean": 2}
WRAPPER = "luma_static_frame_digest"
LAYOUT = "luma_static_prepared_layout"
LAYOUT_SECTION = ".rodata." + LAYOUT
FLAGS = ("-std=c++20", "-Os", "-mlongcalls", "-ffunction-sections", "-fdata-sections",
         "-fstack-usage", "-fno-exceptions", "-fno-rtti", "-Wall", "-Wextra",
         "-Wconversion", "-Wsign-conversion", "-Werror", "-pedantic", "-DLUMA_TARGET_STATIC")
# Compare only selected object sections and matched relocation records.
GROUPS = (".text", ".literal", ".rodata", ".data", ".bss")
DIV_HELPER = re.compile(r"__(?:u?divmod|u?div|u?mod)di[34]")
SECTION = re.compile(r"^RELOCATION RECORDS FOR \[(.+)\]:$")
RELOCATION = re.compile(r"^([0-9a-fA-F]+)\s+(\S+)\s+(.+)$")
HEX = re.compile(r"[0-9a-fA-F]+")
DECIMAL = re.compile(r"[0-9]+")
UNDEFINED = re.compile(r"\s*([Uwv])\s+(\S+)")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def git_blob(path):
    raw = path.read_bytes()
    return hashlib.sha1(f"blob {len(raw)}\0".encode() + raw).hexdigest()


def section_sizes(raw):
    sizes = {}
    for line in raw.splitlines():
        fields = line.split()
        if not fields or not fields[0].startswith(GROUPS):
            continue
        require(len(fields) == 3 and DECIMAL.fullmatch(fields[1]) is not None and
                DECIMAL.fullmatch(fields[2]) is not None, "Malformed selected size row")
        require(fields[0] not in sizes, "Duplicate selected section")
        sizes[fields[0]] = int(fields[1])
    group_bytes = {group: sum(size for name, size in sizes.items()
                              if name == group or name.startswith(group + "."))
                   for group in GROUPS}
    require(group_bytes[".text"] > 0 and sizes.get(".text." + WRAPPER, 0) > 0 and
            sizes.get(LAYOUT_SECTION) == 40, "Missing selected code/layout sections")
    return {"sections": sizes, "group_bytes": group_bytes,
            "layout_witness_bytes": 40, "rodata_except_layout_bytes": group_bytes[".rodata"] - 40}


def retained_symbols(raw):
    expected = {WRAPPER: "T", LAYOUT: "R"}
    found = {}
    for line in raw.splitlines():
        fields = line.split(maxsplit=3)
        if len(fields) != 4 or fields[3] not in expected:
            continue
        address, size, kind, name = fields
        require(name not in found and kind == expected[name] and
                HEX.fullmatch(address) is not None and HEX.fullmatch(size) is not None and
                int(size, 16) > 0, "Malformed/duplicate retained witness")
        found[name] = {"address": int(address, 16), "bytes": int(size, 16), "type": kind}
    require(found.keys() == expected.keys() and found[LAYOUT]["bytes"] == 40,
            "Missing exact retained symbols/layout extent")
    return found


def layout_words(raw, profile):
    require(len(raw) == 40 and profile in PROFILE_NUMBERS, "Malformed layout record")
    words = struct.unpack("<10I", raw)
    require(words[:3] == (0x4C4F4353, 1, PROFILE_NUMBERS[profile]) and words[9] == 4,
            "Layout magic/schema/profile/pointer mismatch")
    for size, align in ((words[3], words[4]), (words[5], words[6]), (words[7], words[8])):
        require(size > 0 and align > 0 and align & (align - 1) == 0 and size % align == 0,
                "Invalid layout extent/alignment")
    require(words[3] >= words[5] + words[7], "Prepared value cannot contain recorded owned types")
    return dict(zip(("magic", "schema", "profile", "prepared_bytes", "prepared_alignment",
                     "mapping_bytes", "mapping_alignment", "palette_bytes", "palette_alignment",
                     "pointer_bytes"), words))


def stack_records(raw):
    records = []
    wrapper = None
    for line in raw.splitlines():
        fields = line.rsplit("\t", 2)
        require(len(fields) == 3 and DECIMAL.fullmatch(fields[1]) is not None and
                fields[2] in ("static", "dynamic", "dynamic,bounded"), "Malformed per-function stack record")
        row = {"function": fields[0], "bytes": int(fields[1]), "classification": fields[2]}
        records.append(row)
        decl = re.fullmatch(r".*target_ocean_probe\.cpp:[0-9]+:[0-9]+:(.+)", row["function"])
        if decl and re.fullmatch(
                r"(?:std::uint64_t|uint64_t|unsigned long long|long long unsigned int) " +
                WRAPPER + r"\([^()]*\)(?: noexcept)?", decl[1]):
            require(wrapper is None and row["classification"] == "static",
                    "Duplicate or non-static wrapper stack record")
            wrapper = row
    require(wrapper is not None, "Missing exact source-located wrapper stack record")
    return {"records": records, "wrapper": wrapper}


def undefined_symbols(raw):
    found = {}
    for line in raw.splitlines():
        if not line.strip():
            continue
        row = UNDEFINED.fullmatch(line)
        require(row is not None, "Malformed undefined-symbol row")
        kind, name = row.groups()
        require(name not in found, "Duplicate undefined symbol")
        found[name] = kind
    return found


def relocations(raw, undefined):
    sections = set()
    external = []
    section = None
    # Symbol+/-hex addend, or symbol unadorned. Match only exact symbol names.
    patterns = {name: re.compile(re.escape(name) + r"(?:[+-]0x[0-9a-fA-F]+)?")
                for name in undefined}
    for line in raw.splitlines():
        line = line.strip()
        marker = SECTION.fullmatch(line)
        if marker:
            section = marker[1]
            require(section not in sections, "Duplicate relocation table")
            sections.add(section)
            continue
        row = RELOCATION.fullmatch(line)
        if row and section is not None:
            for name, pattern in patterns.items():
                if pattern.fullmatch(row[3]):
                    external.append({"section": section, "offset": row[1],
                                     "relocation": row[2], "symbol": name, "value": row[3]})
    require(sections and set(undefined) == {r["symbol"] for r in external},
            "Missing relocation table or unmatched undefined symbol")
    helpers = [r for r in external if DIV_HELPER.fullmatch(r["symbol"])]
    return {"relocation_sections": sorted(sections), "undefined_symbol_relocations": external,
            "division_modulo_64bit_helper_relocations": helpers,
            "wrapper_named_section_matches": [r for r in external
                if r["section"] in (".text." + WRAPPER, ".literal." + WRAPPER)]}


def dependency_set(raw, obj, probe, pinned, expected):
    # Fixed ephemeral paths on Linux have no spaces; reject escaped/unexpected
    # entries rather than silently accept shadow headers or missing evidence.
    tokens = raw.replace("\\\n", " ").split()
    require(tokens and tokens[0] == str(obj) + ":", "Dependency target mismatch")
    actual = tokens[1:]
    wanted = {str(probe), *(str(pinned / path) for path in expected)}
    require(len(actual) == len(set(actual)) and set(actual) == wanted,
            "Exact first-party dependency inventory mismatch: " + json.dumps({
                "missing": sorted(wanted - set(actual)),
                "unexpected": sorted(set(actual) - wanted),
                "duplicate_count": len(actual) - len(set(actual))}, sort_keys=True))
    return sorted(actual)


def main():
    require(len(sys.argv) == 2, "Expected ephemeral work directory")
    work = Path(sys.argv[1]).resolve(strict=True)
    experiment, pinned, sdk = (work / name for name in ("experiment", "pinned", "esp-idf"))
    require(len({p.resolve(strict=True) for p in (experiment, pinned, sdk)}) == 3 and
            all(p.resolve(strict=True).parent == work for p in (experiment, pinned, sdk)),
            "Unsafe or duplicated input directories")
    sys.path.insert(0, str(experiment / "tools"))
    import run_host_qualification as h
    commit = os.environ["GITHUB_SHA"]
    erows, etree = h.checkout(experiment, commit)
    prows, ptree = h.checkout(pinned, PINNED)
    require(ptree == PINNED_TREE, "Pinned effect source tree mismatch")
    h.copy_verified(experiment, None, erows)
    h.copy_verified(pinned, None, prows)
    probe = experiment / "qualification/ocean-dynamics/target_ocean_probe.cpp"
    parser = Path(__file__).resolve()
    evidence = work / "evidence"
    evidence.mkdir(exist_ok=False)
    steps, report, tools = [], {}, {}
    status, error = "FAIL", None
    env = h.environment()
    probe_digest = git_blob(probe)

    def step(name, argv):
        row = h.run([str(v) for v in argv], experiment, env, evidence / (name + ".log"), 120)
        steps.append(row)
        print(name, row["status"], flush=True)
        require(row["status"] == "PASS", name + " command failed")

    def log(name):
        return (evidence / (name + ".log")).read_text(encoding="utf-8")

    try:
        for variant in DEPENDENCIES.values():
            for rel, digest in variant.items():
                require(prows[rel][1] == digest and git_blob(pinned / rel) == digest,
                        "Pinned dependency mismatch: " + rel)
        require(sha256(pinned / OCEAN_HEADER) == OCEAN_SHA256, "EV166A Ocean SHA-256 mismatch")
        step("sdk-commit", ["git", "-C", sdk, "rev-parse", "HEAD"])
        step("sdk-tree", ["git", "-C", sdk, "rev-parse", "HEAD^{tree}"])
        require(log("sdk-commit").strip() == SDK and log("sdk-tree").strip() == SDK_TREE,
                "SDK identity mismatch")
        for name in ("g++", "size", "nm", "objdump", "objcopy"):
            tools[name] = shutil.which("xtensa-esp32-elf-" + name)
            require(tools[name] is not None, "Missing Xtensa " + name)
        step("version", [tools["g++"], "--version"])
        step("version-number", [tools["g++"], "-dumpfullversion"])
        step("machine", [tools["g++"], "-dumpmachine"])
        require(log("version-number").strip() == "15.2.0" and
                log("machine").strip() == "xtensa-esp-elf" and
                sha256(Path(tools["g++"])) == COMPILER_SHA256, "Compiler identity mismatch")
        # Host fixtures check only strict parsers. They do not simulate Xtensa.
        step("parser-fixtures", [sys.executable, "-B", probe.parent / "test_target_ocean_object.py"])
        includes = ["-I", str(pinned / OCEAN_HEADER).rsplit("/", 1)[0]]
        for module in ("contracts", "domain", "effects"):
            includes.extend(["-I", str(pinned / PREFIX / module / "include")])
        for variant, dependencies in DEPENDENCIES.items():
            dst = work / ("compile-" + variant)
            dst.mkdir(exist_ok=False)
            obj, dep, layout = (dst / name for name in ("target_ocean_probe.o", "target_ocean_probe.d", "layout.bin"))
            flags = (*FLAGS, "-DLUMA_PROFILE_" + variant.upper())
            step(variant + "-build", [tools["g++"], *flags, *includes, "-MMD", "-MF", dep, "-c", probe, "-o", obj])
            require(all(p.is_file() and not p.is_symlink() for p in (obj, dep)), "Missing compile outputs")
            # Preserve observed dependency output even when exact ownership fails.
            shutil.copyfile(dep, evidence / (variant + "-dependencies.txt"))
            selected = dependency_set(dep.read_text(), obj, probe, pinned, dependencies)
            step(variant + "-format", [tools["objdump"], "-f", obj])
            fmt = log(variant + "-format").lower()
            require("file format elf32-xtensa-le" in fmt and "architecture: xtensa" in fmt and
                    "has_reloc" in fmt and "exec_p" not in fmt, "Not an ELF32 relocatable Xtensa object")
            step(variant + "-size", [tools["size"], "-A", obj])
            step(variant + "-symbols", [tools["nm"], "-S", "--size-sort", "--demangle", obj])
            step(variant + "-undefined", [tools["nm"], "-u", obj])
            step(variant + "-relocations", [tools["objdump"], "-r", obj])
            step(variant + "-disassembly", [tools["objdump"], "-drC", obj])
            step(variant + "-layout-dump", [tools["objdump"], "-s", "-j", LAYOUT_SECTION, obj])
            step(variant + "-layout-extract", [tools["objcopy"], "-O", "binary", "--only-section=" + LAYOUT_SECTION, obj, layout])
            require(layout.is_file() and not layout.is_symlink(), "Missing layout bytes")
            stack = list(dst.glob("*.su"))
            require(len(stack) == 1 and stack[0].is_file() and not stack[0].is_symlink(),
                    "Missing/ambiguous compiler stack usage record")
            shutil.copyfile(stack[0], evidence / (variant + "-stack.txt"))
            undefined = undefined_symbols(log(variant + "-undefined"))
            report[variant] = {
                "flags": flags, "object_sha256": sha256(obj), "object_file_bytes": obj.stat().st_size,
                "exact_non_system_dependencies": selected,
                "section_sizes": section_sizes(log(variant + "-size")),
                "retained_symbols": retained_symbols(log(variant + "-symbols")),
                "prepared_layout": layout_words(layout.read_bytes(), variant),
                "layout_record_sha256": sha256(layout),
                "stack": stack_records(stack[0].read_text()),
                "undefined_symbols": undefined,
                "relocations": relocations(log(variant + "-relocations"), undefined),
            }
        base, ocean = (report[k]["prepared_layout"] for k in ("basic", "ocean"))
        require(all(base[k] == ocean[k] for k in
                    ("mapping_bytes", "mapping_alignment", "palette_bytes", "palette_alignment", "pointer_bytes")),
                "Shared exact dependency ABI mismatch")
        status = "PASS"
    except (OSError, ValueError, RuntimeError, KeyError) as exc:
        error = repr(exc)
    unchanged = (h.checkout(experiment, commit) == (erows, etree) and
                 h.checkout(pinned, PINNED) == (prows, ptree))
    h.copy_verified(experiment, None, erows)
    h.copy_verified(pinned, None, prows)
    if not unchanged:
        status = "FAIL"
    receipt = {
        "schema": 1, "kind": "isolated-prepared-renderer-xtensa-object-witness",
        "status": status, "commit": commit, "tree": etree, "pinned_commit": PINNED,
        "pinned_tree": ptree, "source_unchanged": unchanged, "dependency_blobs": DEPENDENCIES,
        "ocean_header_sha256": OCEAN_SHA256, "probe_git_blob": probe_digest,
        "probe_sha256": sha256(probe), "parser_sha256": sha256(parser),
        "compiler_sha256": sha256(Path(tools["g++"])) if tools.get("g++") else None,
        "sdk_commit": SDK, "sdk_tree": SDK_TREE, "steps": steps, "profiles": report,
        "error": error,
        "reference_scope": "Basic prepared variant dispatch, not gradient-only or equivalent workload",
        "comparison_scope": "same digest sink and render_each boundary; relocatable object static footprint only",
        "linked": "NOT RUN", "executed": "NOT RUN", "target_time": "NOT RUN",
        "physical": "NOT RUN", "ram_peak_or_resource_admission": "NOT RUN", "product": "NOT RUN",
        "candidate_adopted": False, "flash_authorized": False,
    }
    (evidence / "receipt.json").write_text(json.dumps(receipt, indent=2, sort_keys=True) + "\n",
                                         encoding="utf-8")
    require(all(p.is_file() and not p.is_symlink() and p.stat().st_size <= 256 * 1024
                for p in evidence.iterdir()), "Oversize/nonregular static evidence")
    h.evidence_zip(evidence, work / "native-evidence.zip")
    print(json.dumps({"status": status, "commit": commit, "error": error,
                      "object_profiles": {k: {"groups": v["section_sizes"]["group_bytes"],
                          "layout": v["prepared_layout"], "wrapper_stack_bytes": v["stack"]["wrapper"]["bytes"],
                          "undefined": v["undefined_symbols"],
                          "division_modulo_relocation_count":
                              len(v["relocations"]["division_modulo_64bit_helper_relocations"])}
                          for k, v in report.items()},
                      "candidate_adopted": False}), flush=True)
    raise SystemExit(0 if status == "PASS" else 1)


if __name__ == "__main__":
    main()

