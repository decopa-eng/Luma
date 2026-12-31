#!/usr/bin/env python3
"""Isolated qualification-only GCC/Clang host oracle; no target or product claim."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

BASELINE = "9c9f7bd51550393eeb79cf5948fd8e86f5f27aa9"
PREFIX = "firmware/components/"
REQUIRED = {
    "contracts/include/luma/contracts/geometry.hpp": "9ead96c9fbafaf09bb4fdeac6f1aae0f7f7e3826",
    "contracts/include/luma/contracts/light_patch.hpp": "25c56c97228447fc5ecd94cc3ee320227dc87784",
    "contracts/include/luma/contracts/result.hpp": "9f49cf39b339c8a5619c70e9ab16ff29b3680f09",
    "domain/include/luma/domain/linear_color.hpp": "aea4661b664ed5b7e2815f460735429603368f7b",
    "domain/include/luma/domain/palette.hpp": "156b856942e46106aff063272574aff037d31f22",
    "domain/include/luma/domain/strip_mapping.hpp": "7e208cc8fe54f76fa51be3e3f62605f8c1110165",
}
EXPECTED = (
    "golden[0]=678793618df3516a\n"
    "golden[1]=05d0a068bb4da968\n"
    "golden[2]=31089ab742ee9eb9\n"
    "golden[3]=835d6ad35e6609e5\n"
    "golden[4]=1900b05b0e11b715\n"
    "golden[5]=fc4da363358a0633\n"
    "PASS waves=65536 frames=26502 pixels=1670331 goldens=6\n"
)
MUTANTS = (
    ("ease-round", "s * s + 4096U", "s * s + 0U", "wave oracle"),
    ("time-phase", "elapsed_us % period_us", "((elapsed_us % period_us) / 2U)", "phase oracle"),
    ("counter-direction", "2U * x + 21845U - time.b", "2U * x + 21845U + time.b", "pixel oracle"),
    ("position-round", "65535U + d / 2U", "65535U + 0U", "position oracle"),
    ("group-emission", "sink(offset+i,color)", "sink(offset+0U,color)", "sink order and equivalence"),
)
FLAGS = (
    "-std=c++20", "-O1", "-Wall", "-Wextra", "-Wpedantic", "-Wconversion",
    "-Wsign-conversion", "-Wshadow", "-Werror", "-fno-exceptions", "-fno-rtti",
    "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
    "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def blob(path):
    b = path.read_bytes()
    return hashlib.sha1(b"blob " + str(len(b)).encode("ascii") + b"\0" + b).hexdigest()


def git(source, *args):
    result = subprocess.run(["git", "-C", str(source), *args], check=True,
                            capture_output=True, text=True, timeout=60)
    return result.stdout.strip()


def source_identity(source):
    require(git(source, "rev-parse", "HEAD") == BASELINE, "wrong baseline commit")
    require(not git(source, "status", "--porcelain", "--untracked-files=all"), "dirty baseline")
    for path, digest in REQUIRED.items():
        rel = PREFIX + path
        full = source / rel
        require(full.is_file() and not full.is_symlink(), f"missing/unsafe dependency: {rel}")
        require(git(source, "rev-parse", f"HEAD:{rel}") == digest and blob(full) == digest,
                f"dependency identity mismatch: {rel}")
    return git(source, "rev-parse", "HEAD^{tree}")


def execute(args, cwd, env, log):
    cmd = [str(a) for a in args]
    result = subprocess.run(cmd, cwd=cwd, env=env, capture_output=True,
                            text=True, encoding="utf-8", errors="replace", timeout=120)
    log.write_text(
        json.dumps({"command": cmd, "returncode": result.returncode}, sort_keys=True)
        + "\n--- stdout ---\n" + result.stdout + "\n--- stderr ---\n" + result.stderr,
        encoding="utf-8")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    source = args.source.resolve(strict=True)
    out = args.out.resolve()
    exp = Path(__file__).resolve().parent
    require(not out.is_relative_to(source) and not out.is_relative_to(exp), "output must be separate")
    out.mkdir(parents=True, exist_ok=False)
    tree = source_identity(source)
    header, test = (exp / "ocean_dynamics.hpp", exp / "ocean_dynamics_test.cpp")
    original = header.read_text(encoding="utf-8")
    identities = {p.name: {"git_blob": blob(p), "sha256": sha256(p)}
                  for p in (header, test, Path(__file__).resolve())}
    variants = {"original": exp}
    for name, old, new, _ in MUTANTS:
        require(original.count(old) == 1, f"ambiguous mutation anchor: {name}")
        directory = out / name
        directory.mkdir()
        (directory / header.name).write_text(original.replace(old, new), encoding="utf-8", newline="\n")
        variants[name] = directory
    env = os.environ.copy()
    env.update({"ASAN_OPTIONS": "detect_leaks=1:halt_on_error=1", "UBSAN_OPTIONS": "halt_on_error=1"})
    rows = []
    for compiler in ("g++", "clang++"):
        found = shutil.which(compiler)
        require(found is not None, f"missing required compiler: {compiler}")
        toolchain = execute([found, "--version"], out, env, out / f"{compiler}-version.txt")
        require(toolchain.returncode == 0 and toolchain.stdout, "compiler version missing")
        for name, include in variants.items():
            executable = out / f"{compiler}-{name}"
            build = execute([found, *FLAGS, "-I", include,
                             "-I", source / PREFIX / "contracts/include",
                             "-I", source / PREFIX / "domain/include",
                             test, "-o", executable], out, env, out / f"{compiler}-{name}-build.txt")
            require(build.returncode == 0 and executable.is_file(), f"compile failed: {compiler}/{name}")
            result = execute([executable], out, env, out / f"{compiler}-{name}-run.txt")
            if name == "original":
                require(result.returncode == 0 and result.stdout == EXPECTED and not result.stderr,
                        f"oracle output mismatch: {compiler}")
            else:
                expected = next(e for n, _, _, e in MUTANTS if n == name)
                require(result.returncode == 1 and not result.stdout
                        and result.stderr.startswith(f"FAIL {expected} at ")
                        and len(result.stderr.splitlines()) == 1,
                        f"mutation not rejected by expected oracle: {compiler}/{name}")
            rows.append({"compiler": compiler, "variant": name, "returncode": result.returncode})
    require(source_identity(source) == tree, "baseline source changed")
    require(all(blob(exp / p) == v["git_blob"] and sha256(exp / p) == v["sha256"]
                for p, v in identities.items()), "experiment candidate changed")
    receipt = {
        "status": "PASS", "baseline_commit": BASELINE, "baseline_tree": tree,
        "dependency_blobs": REQUIRED, "candidate_files": identities,
        "checks": {"wave_phases": 65536, "frames": 26502, "pixels": 1670331, "goldens": 6},
        "rows": rows, "native": "NOT RUN", "physical": "NOT RUN", "product": "NOT RUN",
        "candidate_adopted": False, "flash_authorized": False,
    }
    (out / "oracle-receipt.json").write_text(json.dumps(receipt, indent=2, sort_keys=True) + "\n",
                                             encoding="utf-8")
    print(json.dumps(receipt, sort_keys=True), flush=True)


if __name__ == "__main__":
    main()
