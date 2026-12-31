#!/usr/bin/env python3
"""Isolated exact gradient coordinate experiment; no firmware or hardware execution."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import statistics
import subprocess
import sys

BASE = Path(__file__).resolve().parent
BASELINE = "8b7fedbd0469febe291a6add5a0668cc3e1285eb"
HEADERS = {
    "domain/include/luma/domain/strip_mapping.hpp": "7e208cc8fe54f76fa51be3e3f62605f8c1110165",
    "effects/include/luma/effects/basic_effects.hpp": "65dce77cf5a3148384e5a440c1efb3a7fa5ad547",
}
MAPPING = "luma/domain/strip_mapping.hpp"
FLAGS = ["-std=c++20", "-Os", "-fno-exceptions", "-fno-rtti", "-Wall", "-Wextra",
         "-Wconversion", "-Wsign-conversion", "-Werror", "-pedantic"]
SAN = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-sanitize-recover=all"]
CASES = (
    ("rounding", "remainder_(denominator/2U)", "remainder_(0U)", 40),
    ("carry", "remainder_>=gap_", "remainder_>gap_", 40),
    ("borrow", "remainder_<residue_", "remainder_<=residue_", 40),
    ("high endpoint", "value_(denominator && high_endpoint?65535U:0U)", "value_((void(high_endpoint),0U))", 40),
    ("plateau", "else if (index<prior) position.retreat();", "else position.retreat();", 5),
)
KEYS = {(n, group, flags) for n in (100, 150, 300, 1000) for group in (1, 4, 17, n) for flags in range(4)}
BENCH = re.compile(r"bench n=(\d+) group=(\d+) flags=(\d+) frames=(\d+) ns=(\d+) hash=([0-9a-f]{16})")
VERIFY = re.compile(r"verify frames=18752 pixels=5417280 extreme_runs=200 hash=e8533ac67c233ee2 mapping=(\d+) prepared=(\d+)")
RECURRENCE = "recurrence: 3130010 exact directed coordinate observations"


def blob(path):
    raw = path.read_bytes()
    return hashlib.sha1(f"blob {len(raw)}\0".encode() + raw).hexdigest()


def invoke(argv, path=None, expected=0, diagnostic=None, timeout=120):
    argv = [str(x) for x in argv]
    print("+", " ".join(argv), flush=True)
    r = subprocess.run(argv, text=True, capture_output=True, timeout=timeout, check=False)
    if path is not None:
        path.write_text(r.stdout + ("\nSTDERR:\n"+r.stderr if r.stderr else ""), encoding="utf-8")
    if r.returncode != expected or (diagnostic is not None and r.stderr.strip() != diagnostic):
        raise RuntimeError(f"expected exit={expected} diagnostic={diagnostic!r}; got {r.returncode}: {r.stderr[-4000:]}")
    return r.stdout


def need(name):
    v = shutil.which(name)
    if not v:
        raise RuntimeError(f"Required tool missing: {name}")
    return v


def bench_rows(raw):
    rows = {}
    for line in raw.splitlines():
        m = BENCH.fullmatch(line)
        if not m:
            raise RuntimeError("Unexpected benchmark row")
        n, group, flags, frames, ns = (int(v) for v in m.groups()[:5])
        key = (n, group, flags)
        if key in rows or frames != 2500 or ns < 1:
            raise RuntimeError(f"Invalid or duplicate row: {key}")
        rows[key] = (frames, ns, m.group(6))
    if rows.keys() != KEYS:
        raise RuntimeError("Missing or unexpected benchmark workload")
    return rows


def compile_flags(source, overlay, variant):
    flags = ["-I", str(overlay)] + FLAGS
    if variant == "candidate":
        flags += ["-DLUMA_CANDIDATE"]
    for module in ("contracts", "domain", "effects"):
        flags += ["-I", str(source/"firmware/components"/module/"include")]
    return flags


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source", type=Path, required=True, help="clean exact baseline checkout")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--compiler", action="append", help="repeat; defaults to g++ and clang++")
    p.add_argument("--pairs", default=5, type=int)
    args = p.parse_args()
    if not 3 <= args.pairs <= 10:
        p.error("3–10 alternating paired repetitions required")
    source, out = args.source.resolve(), args.out.resolve()
    if invoke(["git", "-C", source, "rev-parse", "HEAD"]).strip() != BASELINE:
        raise RuntimeError("Wrong exact baseline commit")
    def check_clean():
        if invoke(["git", "-C", source, "status", "--porcelain", "--untracked-files=all"]).strip():
            raise RuntimeError("Baseline checkout modified")
    check_clean()
    out.mkdir(parents=True, exist_ok=False)
    identity = {}
    for relative, expected in HEADERS.items():
        original = source/"firmware/components"/relative
        header = Path(relative.split("/include/",1)[1])
        baseline = BASE/"baseline/include"/header
        candidate = BASE/"candidate/include"/header
        if blob(original) != expected or blob(baseline) != expected:
            raise RuntimeError(f"Baseline blob mismatch: {relative}")
        identity[relative] = {"baseline": expected, "candidate": blob(candidate)}
    metadata = {"baseline_commit": BASELINE, "headers": identity,
        "fixture": blob(BASE/"gradient_position_comparison.cpp"), "probe": blob(BASE/"target_probe.cpp"),
        "host": platform.platform(), "machine": platform.machine(), "python": sys.version,
        "cpu_count": os.cpu_count(), "pairs": args.pairs, "flags": FLAGS, "sanitizers": SAN,
        "candidate_adopted": False, "physical": "NOT RUN", "native": "NOT RUN", "product": "NOT RUN"}
    cpuinfo = Path("/proc/cpuinfo")
    if cpuinfo.exists():
        metadata["cpu_model"] = next((l for l in cpuinfo.read_text().splitlines() if l.startswith("model name")), "unavailable")
    (out/"metadata.json").write_text(json.dumps(metadata,indent=2)+"\n",encoding="utf-8")
    compilers = [need(c) for c in (args.compiler or ["g++", "clang++"])]
    size, nm, objdump = [need(c) for c in ("size","nm","objdump")]
    fixture = BASE/"gradient_position_comparison.cpp"
    for i, cxx in enumerate(compilers):
        folder = out/f"compiler-{i}"
        folder.mkdir()
        invoke([cxx,"--version"], folder/"version.txt")
        invoke([cxx,"-dumpmachine"], folder/"machine.txt")
        common_verify, executables = {}, {}
        for variant in ("baseline","candidate"):
            target = folder/variant
            target.mkdir()
            inc = BASE/variant/"include"
            flags = compile_flags(source, inc, variant)
            unit = target/"unit"
            invoke([cxx,*flags,*SAN,fixture,"-o",unit])
            text = invoke([unit],target/"unit.txt")
            lines = text.splitlines()
            if len(lines) != (2 if variant=="candidate" else 1) or not VERIFY.fullmatch(lines[-1]):
                raise RuntimeError("Unexpected complete verification output")
            if variant=="candidate" and lines[0]!=RECURRENCE:
                raise RuntimeError("Missing exact recurrence observations")
            common_verify[variant] = lines[-1]
            # Existing strict golden suites use the real unchanged transitive headers.
            for name in ("basic_effects_test","segmented_effects_test","independent_segments_test"):
                src = source/"tests/unit"/(name+".cpp")
                exe = target/name
                invoke([cxx,*flags,*SAN,src,"-o",exe])
                invoke([exe],target/(name+".txt"))
            exe = target/"benchmark"
            invoke([cxx,*flags,fixture,"-o",exe])
            executables[variant] = exe
            obj = target/"probe.o"
            invoke([cxx,*flags,"-ffunction-sections","-fdata-sections","-fstack-usage","-c",BASE/"target_probe.cpp","-o",obj])
            invoke([size,"-A",obj],target/"size.txt")
            syms = invoke([nm,"-S","--size-sort","--demangle",obj],target/"symbols.txt")
            if not all(v in syms for v in ("luma_static_gradient_positions","luma_static_prepared_gradient")):
                raise RuntimeError("Static code witness missing")
            invoke([objdump,"-drC",obj],target/"disassembly.txt")
            if len(list(target.glob("*.su"))) != 1:
                raise RuntimeError("Missing or ambiguous per-function static stack report")
        if common_verify["baseline"] != common_verify["candidate"]:
            raise RuntimeError("Shared exact verification or resident type extent mismatch")
        # Exact fault diagnostics, isolated from baseline and candidate originals.
        for j,(name,old,new,code) in enumerate(CASES):
            mutant = folder/f"mutant-{j}"
            mutant.mkdir()
            header = mutant/MAPPING
            header.parent.mkdir(parents=True)
            original = (BASE/"candidate/include"/MAPPING).read_text(encoding="utf-8")
            if original.count(old)!=1:
                raise RuntimeError("Missing/ambiguous mutation anchor")
            header.write_text(original.replace(old,new),encoding="utf-8")
            # The patched mapping header wins; the candidate effects header
            # is found in the subsequent overlay.
            flags = ["-I",str(mutant)] + compile_flags(source,BASE/"candidate/include","candidate")
            exe = mutant/"unit"
            invoke([cxx,*flags,fixture,"-o",exe])
            invoke([exe],mutant/"exact-exit.txt",expected=code,diagnostic=f"assertion {code}")
            (mutant/"accepted.json").write_text(json.dumps({"name":name,"expected_exit":code,"actual_exit":code})+"\n",encoding="utf-8")
        warm = {v:bench_rows(invoke([exe,"--benchmark"],folder/f"warm-{v}.txt")) for v,exe in executables.items()}
        samples = {k:[] for k in KEYS}
        stable = lambda row: (row[0],row[2])
        for pair in range(args.pairs):
            order = ("baseline","candidate") if pair%2==0 else ("candidate","baseline")
            observed = {v:bench_rows(invoke([executables[v],"--benchmark"],folder/f"pair-{pair}-{v}.txt")) for v in order}
            for key in KEYS:
                old,new = observed["baseline"][key],observed["candidate"][key]
                if stable(old)!=stable(new) or stable(old)!=stable(warm["baseline"][key]) or stable(new)!=stable(warm["candidate"][key]):
                    raise RuntimeError(f"Timed checksum mismatch: {key} pair {pair}")
                samples[key].append((old[1]/old[0],new[1]/new[0]))
        with (folder/"summary.csv").open("w",encoding="utf-8",newline="") as f:
            w=csv.writer(f)
            w.writerow(["pixels","group","flags","baseline_median_ns_per_frame","candidate_median_ns_per_frame",
                        "median_paired_ratio","min_ratio","max_ratio","pairs"])
            for key, times in sorted(samples.items()):
                a,b = zip(*times); ratios=[n/o for o,n in times]
                w.writerow([*key,statistics.median(a),statistics.median(b),statistics.median(ratios),min(ratios),max(ratios),len(times)])
        print(f"{cxx}: exact shared verification, 3 golden suites per variant, 5 exact faults, {len(KEYS)} workloads and {args.pairs} pairs",flush=True)
    check_clean()


if __name__=="__main__":
    main()
