#!/usr/bin/env python3
"""Local compile/link only; never flash, provision, install SDK or publish an image."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

CANDIDATE = "051e4c4eb20346e043cdd47bc388fde75ff8af63"
ROOT = Path(__file__).resolve().parents[1]


def git_text(sdk, *args):
    return subprocess.check_output(["git", "-C", str(sdk), *args], text=True, timeout=60).rstrip("\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", choices=("esp32", "esp32c3"), required=True)
    parser.add_argument("--output", type=Path, required=True, help="new parent/target build directory")
    args = parser.parse_args()
    sdk_value = os.environ.get("IDF_PATH")
    if not sdk_value:
        parser.error("IDF_PATH required; activate a verified SDK environment first")
    sdk = Path(sdk_value).resolve()
    if not (sdk / "tools/idf.py").is_file() or not (sdk / "tools/cmake/project.cmake").is_file():
        parser.error("missing native SDK files")
    if git_text(sdk, "rev-parse", "HEAD") != CANDIDATE:
        parser.error("SDK is not the preferred qualification candidate commit; no release lock implied")
    if git_text(sdk, "status", "--porcelain", "--untracked-files=normal", "--ignore-submodules=none"):
        parser.error("SDK working tree is not clean")
    if any(not line.startswith(" ") for line in git_text(sdk, "submodule", "status", "--recursive").splitlines()):
        parser.error("SDK submodules are absent or differ from the candidate")
    out = args.output.resolve()
    if out.name != args.target or out == ROOT or ROOT in out.parents or out == sdk or sdk in out.parents or out.exists():
        parser.error("output must be a new directory outside the repository and SDK named for the target")
    out.mkdir(parents=True, exist_ok=False)
    command = [sys.executable, str(sdk / "tools/idf.py"), "-C", str(ROOT / "firmware"), "-B", str(out),
               "-DLUMA_BUILD_MODE=qualification", "-DIDF_TARGET=" + args.target,
               "-DSDKCONFIG=" + str(out / "sdkconfig"), "build"]
    print("Qualification only; no flash or release. SDK", CANDIDATE, flush=True)
    print(command, flush=True)
    # Native build failure remains failure. No retry, fallback or flash action.
    return subprocess.run(command, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
