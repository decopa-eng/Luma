#!/usr/bin/env python3
"""Offline exact-blob gzip witness generator. No product bundle or server."""
import argparse
import gzip
import hashlib
import json
import struct
from pathlib import Path
import zlib

PINNED = {
    "index.html": ("2081c905692d7a6354e0580e53131367489ac085", "index_html"),
    "app.js": ("68f07a7ad6dac5bd030da314c1d317abea9e5533", "app_js"),
    "style.css": ("b32688740fcb7e396eead24273bf3d895acdefe3", "style_css"),
    "demo-model.js": ("0d9897421fb79403b8c9b3d02d0facb3ba7d84af", "demo_model_js"),
    "registry.generated.js": ("4b16d6abe5c65ddb7bcf495117e0f8c66192e5cc", "registry_generated_js"),
}
HEADER = bytes.fromhex("1f8b08000000000002ff")  # MTIME=0, no optional fields, XFL=2, OS=255
MAX_RAW = 65536
INITIAL_GOAL = 48 * 1024
TOTAL_GOAL = 96 * 1024
RECOVERY_GOAL = 12 * 1024


def demand(condition, problem):
    if not condition:
        raise ValueError(problem)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def git_blob(raw):
    return hashlib.sha1(f"blob {len(raw)}\0".encode("ascii") + raw).hexdigest()


def read_pinned(directory):
    directory = directory.absolute()
    demand(not any(p.is_symlink() for p in (directory, *directory.parents)),
           "asset root symlink")
    demand(directory.is_dir(), "asset directory missing")
    directory = directory.resolve(strict=True)
    raw = {}
    for name, (blob, _) in PINNED.items():
        path = directory / name
        demand(not path.is_symlink() and path.is_file(), f"asset path: {name}")
        with path.open("rb") as stream:
            data = stream.read(MAX_RAW + 1)
        demand(0 < len(data) <= MAX_RAW and git_blob(data) == blob, f"asset identity: {name}")
        raw[name] = data
    # Exact ordered five-blob closure. Other fixture/test files in the
    # source directory are intentionally neither read nor embedded.
    return raw


def validate_member(source, member):
    demand(0 < len(source) <= MAX_RAW and 18 < len(member) <= MAX_RAW + 1024,
           "member bounds")
    demand(member[:10] == HEADER, "gzip header")
    crc, size = struct.unpack("<II", member[-8:])
    demand(crc == zlib.crc32(source) and size == len(source), "gzip trailer")
    # Verify this one raw DEFLATE stream, not a concatenated gzip file,
    # with a bounded output and exact input consumption.
    decoder = zlib.decompressobj(-15)
    decoded = decoder.decompress(member[10:-8], len(source) + 1)
    demand(decoder.eof and not decoder.unconsumed_tail and not decoder.unused_data
           and decoded == source, "raw DEFLATE stream")
    demand(gzip.decompress(member) == source, "gzip roundtrip")


def compress(source):
    demand(0 < len(source) <= MAX_RAW, "source bounds")
    enc = zlib.compressobj(level=9, method=zlib.DEFLATED, wbits=-15,
                           memLevel=8, strategy=zlib.Z_DEFAULT_STRATEGY)
    member = HEADER + enc.compress(source) + enc.flush(zlib.Z_FINISH)
    member += struct.pack("<II", zlib.crc32(source), len(source))
    validate_member(source, member)
    return member


def bundle_digest(members):
    # Versioned, ordered, unambiguous digest of byte members, not an
    # attestation of same bundle on two real boards.
    demand(tuple(members) == tuple(PINNED), "bundle ordered closure")
    digest = hashlib.sha256(b"LUMA-QUAL-WEB-ASSETS-v1\0")
    for name, member in members.items():
        label = name.encode("ascii")
        digest.update(struct.pack("<II", len(label), len(member)))
        digest.update(label)
        digest.update(member)
    return digest.hexdigest()


def cpp_bytes(members):
    lines = ["// Generated qualification-only pinned gzip bytes. No product asset registry.",
             'extern "C" {']
    for name, member in members.items():
        ident = PINNED[name][1]
        # Explicit external linkage, one immutable section each.
        lines.append('alignas(4) extern const unsigned char luma_qual_web_' + ident +
                     '[] __attribute__((used, section(".rodata.luma_qual_web_' + ident + '"))) = {')
        for begin in range(0, len(member), 16):
            lines.append("    " + ", ".join(f"0x{b:02x}" for b in member[begin:begin + 16]) + ",")
        lines.append("};")
    return ("\n".join([*lines, "}", ""])).encode("ascii")


def emit(raw, out):
    demand(tuple(raw) == tuple(PINNED), "input ordered closure")
    out.mkdir(exist_ok=False)
    members = {}
    reports = {}
    for name, data in raw.items():
        demand(git_blob(data) == PINNED[name][0], "input identity changed")
        member = compress(data)
        members[name] = member
        (out / (name + ".gz")).write_bytes(member)
        reports[name] = {"source_git_blob": git_blob(data), "raw_sha256": sha(data),
                         "raw_bytes": len(data), "gzip_sha256": sha(member),
                         "gzip_bytes": len(member), "symbol": "luma_qual_web_" + PINNED[name][1]}
    cpp = cpp_bytes(members)
    (out / "assets.cpp").write_bytes(cpp)
    total_raw = sum(map(len, raw.values()))
    total_gzip = sum(map(len, members.values()))
    demand(total_gzip <= INITIAL_GOAL and total_gzip <= TOTAL_GOAL,
           "isolated five-asset compressed-size witness exceeds A11 comparison")
    report = {
        "schema": 1, "scope": "PINNED_FIVE_MOCK_ASSETS_ONLY",
        "gzip_profile": "raw-deflate-level9-mem8-default; mtime0-xfl2-os255",
        "zlib_compile_version": zlib.ZLIB_VERSION, "zlib_runtime_version": zlib.ZLIB_RUNTIME_VERSION,
        "asset_order": list(PINNED), "assets": reports, "raw_total_bytes": total_raw,
        "gzip_total_bytes": total_gzip, "bundle_sha256": bundle_digest(members),
        "generator_cpp_sha256": sha(cpp), "a11_initial_goal_bytes": INITIAL_GOAL,
        "a11_total_goal_bytes": TOTAL_GOAL, "a11_recovery_goal_bytes": RECOVERY_GOAL,
        "a11_initial_and_total_comparison_only": "UNDER_GOALS_FOR_FIVE_MOCK_ASSETS",
        "recovery_bundle": "NOT INCLUDED", "actual_a11_acceptance": "NOT RUN",
        "cross_zlib_reproducibility": "NOT ATTESTED",
        "product_delivery": "NOT RUN", "physical": "NOT RUN", "flash_authorized": False,
    }
    (out / "manifest.json").write_bytes((json.dumps(report, indent=2, sort_keys=True) + "\n").encode("ascii"))
    return report


def prepare(directory, out):
    directory = directory.absolute()
    demand(not any(p.is_symlink() for p in (directory, *directory.parents)), "asset root symlink")
    directory = directory.resolve(strict=True)
    out = out.absolute()
    demand(out.parent.is_dir() and not out.exists() and not out.is_symlink(),
           "fresh output parent required")
    demand(not any(p.is_symlink() for p in out.parents), "output parent symlink")
    out = out.parent.resolve(strict=True) / out.name
    demand(not out.is_relative_to(directory) and not directory.is_relative_to(out),
           "separate output/source required")
    raw = read_pinned(directory)
    out.mkdir(exist_ok=False)
    a = emit(raw, out / "first")
    b = emit(raw, out / "second")
    demand(a == b and read_pinned(directory) == raw, "source or generation changed")
    files = {"assets.cpp", "manifest.json", *(name + ".gz" for name in PINNED)}
    for child in ("first", "second"):
        demand({p.name for p in (out / child).iterdir()} == files, "output closure")
    for name in files:
        demand((out / "first" / name).read_bytes() == (out / "second" / name).read_bytes(),
               f"deterministic emission mismatch: {name}")
    receipt = {**a, "independent_emissions": 2, "all_seven_output_files_byte_equal": True,
               "independent_raw_and_gzip_roundtrips_per_emission": 5}
    (out / "receipt.json").write_bytes((json.dumps(receipt, indent=2, sort_keys=True) + "\n").encode("ascii"))
    return receipt


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--assets", required=True, type=Path)
    ap.add_argument("--output", required=True, type=Path)
    args = ap.parse_args()
    receipt = prepare(args.assets, args.output)
    print(json.dumps(receipt, sort_keys=True))
