#!/usr/bin/env python3
"""Compare isolated ESP32 -Os and -O2 qualification builds, not run firmware.

Only the pinned SDK's existing optimization choice is used. Both profiles
enable the reproducible Picolibc candidate. No LTO, timing, target execution,
downloads, flash, product or release action is authorized by this runner.
"""
import argparse
import difflib
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shlex
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
from audit_qualification import (OPTIMIZATION_FLAGS, OPTIMIZATION_CONFIG,
                                 config_values, expand_sdk_response, read_local,
                                 require, sha, strict_json)
from build_qualification import CANDIDATE, ROOT, git_text, verify_checkout
from run_evidence_batch import run_step
from run_reproducibility_comparison import (SDK_TREE, TOKEN, dig, fresh_output,
                                           observe, PROJECT)

PROFILES = ("size", "performance")
REPORT = "optimization_comparison.json"
OPT_TOKEN = "<EXACT_OPTIMIZATION_CHOICE>"
PERFORMANCE_MARKER_NAME = "LUMA_QUALIFICATION_PERFORMANCE"
PERFORMANCE_MARKER = "-D" + PERFORMANCE_MARKER_NAME + "=1"
ARGV_CONTROL = "same_first_party_expanded_argv_except_optimization_and_profile_marker"
POLICY_CONTROL = "same_first_party_expanded_argv_except_exact_pinned_sdk_profile_bundle_and_marker"
PUBLIC_ARGV_ENV = "LUMA_PUBLIC_ARGV_DIAGNOSTICS"
POLICY_SOURCE = {
    "path": "CMakeLists.txt", "bytes": 14747,
    "git_blob": "c87bc17b38c49b5a2b619856c76098ae641e8ae8",
    "sha256": "9e73134690cfad9bc81f145c00e955cd17392eac00d56d9c76af640811149992",
    "sdk_commit": CANDIDATE, "sdk_tree": SDK_TREE,
    "size_sequence": ["-Os", "-freorder-blocks", "-mno-target-align"],
    "performance_sequence": ["-O2"],
}
SIZE_EXTRAS = tuple(POLICY_SOURCE["size_sequence"][1:])
MAX_ARGV_COUNT = 512
MAX_ARGV_TOKEN_BYTES = 8192
MAX_ARGV_ROW_BYTES = 128 * 1024
# Public qualification compile definitions, not a general macro export.
PUBLIC_DEFINES = {
    "-DESP_PLATFORM", '-DIDF_VER="051e4c4e"', "-DLUMA_QUALIFICATION_ONLY=1",
    PERFORMANCE_MARKER, "-DSOC_MMU_PAGE_SIZE=CONFIG_MMU_PAGE_SIZE",
    "-DSOC_XTAL_FREQ_MHZ=CONFIG_XTAL_FREQ", "-D_GLIBCXX_HAVE_POSIX_SEMAPHORE",
    "-D_GLIBCXX_USE_POSIX_SEMAPHORE", "-D_GNU_SOURCE", "-D_POSIX_READER_WRITER_LOCKS",
    "-D__PICOLIBC_ERRNO_FUNCTION=__errno",
}
# These two aliases to the size choice are in pinned SDK sdkconfig.rename
# blob b727f20c44a4408b96b6a6cfd7cd2e14c9afc422. No prefix allowlist.
ALIASES = {"CONFIG_OPTIMIZATION_LEVEL_RELEASE": OPTIMIZATION_CONFIG["size"],
           "CONFIG_COMPILER_OPTIMIZATION_LEVEL_RELEASE": OPTIMIZATION_CONFIG["size"]}
CHOICES = set(OPTIMIZATION_CONFIG.values())
ALLOWED_CONFIG_DIFFERENCES = CHOICES | set(ALIASES)
FIRST_PARTY = ("qualification_core.cpp", "qualification_main.cpp")
HEADER_PATHS = ("config/sdkconfig.h", "bootloader/config/sdkconfig.h")


def digest_json(value):
    return sha(json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True).encode("ascii"))


def verify_sdk_policy(sdk):
    """Bind the declared policy to the actual pinned root CMake file."""
    raw = read_local(sdk, POLICY_SOURCE["path"], 256 * 1024)
    blob = hashlib.sha1(b"blob " + str(len(raw)).encode("ascii") + b"\0" + raw).hexdigest()
    require(len(raw) == POLICY_SOURCE["bytes"] and sha(raw) == POLICY_SOURCE["sha256"] and
            blob == POLICY_SOURCE["git_blob"] and
            git_text(sdk, "rev-parse", "HEAD:CMakeLists.txt") == blob,
            "pinned SDK optimization policy source mismatch")
    return dict(POLICY_SOURCE)


def public_argv_context(root, sdk, out, env=None):
    """Raw command export is opt-in only on this public, ephemeral CI layout."""
    env = os.environ if env is None else env
    require(env.get(PUBLIC_ARGV_ENV) == "1" and env.get("GITHUB_ACTIONS") == "true" and
            env.get("RUNNER_OS") == "Linux" and env.get("RUNNER_ENVIRONMENT") == "github-hosted",
            "public argv export requires explicit standard GitHub Linux runner opt-in")
    runner_temp = Path(env.get("RUNNER_TEMP", ""))
    require(runner_temp.is_absolute() and runner_temp == Path("/home/runner/work/_temp"),
            "public argv runner temp boundary")
    anchor = runner_temp / "luma-ev135"
    require(root == anchor / "luma" and sdk == anchor / "esp-idf" and
            out.name == "optimization" and out.parent.parent == Path("/tmp") and
            re.fullmatch(r"luma-dsp-opt-research-[a-z0-9_]+", out.parent.name) is not None,
            "public argv checkout/build path boundary")
    return {"checkout_anchor": str(anchor), "optimization_output": str(out)}


def public_argv(raw, build, profile, context):
    """Bound and verify the exact selected argv, without serializing any env."""
    require(isinstance(raw, list) and 0 < len(raw) <= MAX_ARGV_COUNT and
            all(isinstance(x, str) and 0 < len(x) <= MAX_ARGV_TOKEN_BYTES and
                re.fullmatch(r'[-A-Za-z0-9_./=+,:~"<>]+', x) is not None for x in raw),
            "public argv token/count boundary")
    require(len(json.dumps(raw, ensure_ascii=True).encode("ascii")) <= MAX_ARGV_ROW_BYTES,
            "public argv row byte boundary")
    anchor = PurePosixPath(context["checkout_anchor"])
    out = PurePosixPath(context["optimization_output"])
    build = PurePosixPath(build.as_posix())
    require(build == out / profile / "esp32", "public argv selected build root")
    for token in raw:
        require(not re.search(r"(?:password|passwd|secret|credential|authorization|bearer|access_token|api_key)[:=]",
                              token, re.IGNORECASE) and not token.startswith(("-U", "@")),
                "public argv credential/response token boundary")
        require(not token.startswith("-D") or token in PUBLIC_DEFINES,
                "public argv unknown compile definition rejected")
        for part in token.split("="):
            if part.startswith(("-I/", "-L/")):
                part = part[2:]
            if not part.startswith("/"):
                continue
            path = PurePosixPath(part)
            public_replacement = re.fullmatch(r"/(?:IDF|IDF_PROJECT|IDF_BUILD|TOOLCHAIN|COMPONENT_[A-Z0-9_]+_DIR)", part)
            require(".." not in path.parts and
                    (path.is_relative_to(anchor) or path.is_relative_to(build) or public_replacement is not None),
                    "public argv path outside ephemeral roots")
    return raw


def profile_config(config, profile):
    """Require the resolved app choice and its exact aliases (if present)."""
    selected = OPTIMIZATION_CONFIG[profile]
    require(config.get(selected) == "y" and all(config.get(k, "n") == "n"
            for k in CHOICES - {selected}), "wrong app optimization choice")
    require(config.get("CONFIG_LIBC_PICOLIBC") == "y" and
            config.get("CONFIG_APP_REPRODUCIBLE_BUILD") == "y" and
            config.get("CONFIG_COMPILER_HIDE_PATHS_MACROS") == "y",
            "not the reproducible Picolibc candidate")
    for key, canonical in ALIASES.items():
        if key in config:
            require(config[key] == config.get(canonical, "n"), "inconsistent optimization alias: " + key)
    return {key: config.get(key, "n") for key in sorted(ALLOWED_CONFIG_DIFFERENCES)}


def header_projection(raw, profile):
    """Keep all generated header bytes except the exact app choice defines."""
    selected = OPTIMIZATION_CONFIG[profile]
    seen, retained = {}, []
    for line in raw.decode("ascii").splitlines(keepends=True):
        m = re.fullmatch(r"\s*#\s*define\s+(CONFIG_[A-Z0-9_]+)\s+([^\r\n]+)\r?\n?", line)
        if m and m[1] in ALLOWED_CONFIG_DIFFERENCES:
            require(m[1] not in seen, "duplicate optimization header macro")
            seen[m[1]] = m[2].strip()
        else:
            retained.append(line)
    require(seen.get(selected) == "1" and not (CHOICES - {selected}) & seen.keys(),
            "generated header optimization choice")
    for key, canonical in ALIASES.items():
        if key in seen:
            require(canonical == selected and seen[key] in ("1", canonical),
                    "generated header optimization alias")
    return {"raw": dig(raw), "non_optimization_sha256": sha("".join(retained).encode("ascii")),
            "optimization_definitions": seen}


def project_argv(argv, build, profile, *, need_choice):
    """Project the own root, exact -Os/-O2 token and sole opt-in guard marker.

    Performance must carry exactly one explicit compile marker on each app
    row and size must carry none. Only this exact token is removed. Malformed,
    duplicated, split or undefining variants are rejected, and every other
    argument retains its order/count. The optimization token still occupies
    the same projected position/count; any other -O or -flto is rejected.
    This is a diagnostic, not proof of behavior or full package lock.
    """
    flag = OPTIMIZATION_FLAGS[profile]
    pattern = re.compile(re.escape(str(build)) + r"(?=$|[/\s'\"=,])")
    projected, opt_count, root_count, marker_count = [], 0, 0, 0
    for arg in argv:
        require(isinstance(arg, str) and TOKEN not in arg and OPT_TOKEN not in arg,
                "optimization projection argument")
        require(not arg.startswith("-flto"), "LTO not part of this experiment")
        if PERFORMANCE_MARKER_NAME in arg:
            require(profile == "performance" and arg == PERFORMANCE_MARKER,
                    "invalid performance profile marker")
            marker_count += 1
            continue
        if arg.startswith("-O"):
            require(arg == flag, "additional or conflicting optimization argument")
            projected.append(OPT_TOKEN)
            opt_count += 1
        else:
            normalized, count = pattern.subn(TOKEN, arg)
            projected.append(normalized)
            root_count += count
    require(not need_choice or opt_count > 0, "missing effective app optimization token")
    require(marker_count == (1 if profile == "performance" else 0),
            "missing or duplicate performance profile marker")
    return {"sha256": digest_json(projected), "arguments": len(projected),
            "raw_arguments": len(argv), "performance_profile_marker_tokens": marker_count,
            "optimization_tokens": opt_count, "build_root_replacements": root_count}


def projected_argv_pair_matches(av, bv):
    """Check both exact first-party rows and the observed marker asymmetry."""
    def valid(row, count):
        return (isinstance(row, dict) and
                isinstance(row.get("sha256"), str) and re.fullmatch(r"[0-9a-f]{64}", row["sha256"]) is not None and
                all(type(row.get(k)) is int for k in ("arguments", "raw_arguments",
                    "optimization_tokens", "performance_profile_marker_tokens")) and
                row["performance_profile_marker_tokens"] == count and
                row["raw_arguments"] == row["arguments"] + count and
                0 < row["optimization_tokens"] <= row["arguments"])
    return (isinstance(av, dict) and isinstance(bv, dict) and set(av) == set(bv) == set(FIRST_PARTY) and
            all(valid(av[name], 0) and valid(bv[name], 1) and
                all(av[name][key] == bv[name][key] for key in ("sha256", "arguments", "optimization_tokens"))
                for name in FIRST_PARTY))


def policy_project_argv(argv, build, profile):
    """Only the exact ordered, single SDK bundle may be projected."""
    sequence = POLICY_SOURCE[profile + "_sequence"]
    require(argv.count(sequence[0]) == 1, "policy requires one optimization token")
    index = argv.index(sequence[0])
    require(argv[index:index + len(sequence)] == sequence, "pinned SDK policy order")
    require(all(argv.count(extra) == (1 if profile == "size" else 0)
                for extra in SIZE_EXTRAS), "pinned SDK policy extra count")
    adjusted = argv[:index + 1] + argv[index + len(sequence):]
    return project_argv(adjusted, build, profile, need_choice=True)


def policy_pair_matches(a, b, context):
    """Reconstruct strict and policy projections from both exact public rows."""
    try:
        out = PurePosixPath(context["optimization_output"])
        require(set(context) == {"checkout_anchor", "optimization_output"},
                "unexpected public argv context")
        anchor = PurePosixPath(context["checkout_anchor"])
        require(anchor == PurePosixPath("/home/runner/work/_temp/luma-ev135") and
                out.name == "optimization" and out.parent.parent == PurePosixPath("/tmp") and
                re.fullmatch(r"luma-dsp-opt-research-[a-z0-9_]+", out.parent.name) is not None,
                "invalid public argv context")
        projected = []
        for evidence, profile in ((a, "size"), (b, "performance")):
            raw_rows = evidence["public_first_party_argv"]
            strict = evidence["first_party_expanded_argv"]
            require(set(raw_rows) == set(strict) == set(FIRST_PARTY), "public argv inventory")
            build = out / profile / "esp32"
            rows = {}
            for name in FIRST_PARTY:
                raw = public_argv(raw_rows[name], build, profile, context)
                require(project_argv(raw, build, profile, need_choice=True) == strict[name],
                        "raw/strict projection mismatch")
                rows[name] = policy_project_argv(raw, build, profile)
            projected.append(rows)
        return projected_argv_pair_matches(*projected)
    except (ValueError, KeyError, TypeError, AttributeError):
        return False


def observed_first_party(build, root, profile, hashes, context=None):
    raw = read_local(build, "compile_commands.json", 128 * 1024 * 1024)
    require(dig(raw) == hashes["compile_commands.json"], "compile database drift")
    rows = strict_json(raw)
    require(isinstance(rows, list) and 0 < len(rows) <= 20000, "compile database shape")
    expected = {(root / "firmware/main" / name).resolve(): name for name in FIRST_PARTY}
    observed = {}
    response_hashes = {}
    public = {}
    for row in rows:
        cwd = Path(row["directory"]).resolve(strict=True)
        source = (cwd / row["file"]).resolve()
        if source not in expected:
            continue
        name = expected[source]
        require(name not in observed, "duplicate first-party compile row")
        argv = row.get("arguments") or shlex.split(row["command"])
        require(isinstance(argv, list) and argv and all(isinstance(a, str) for a in argv),
                "compile arguments")
        expanded = expand_sdk_response(argv, cwd, build, ("cxxflags",), response_hashes, "optimization compile")
        observed[name] = project_argv(expanded, build, profile, need_choice=True)
        if context is not None:
            public[name] = public_argv(expanded, build, profile, context)
    require(set(observed) == set(FIRST_PARTY), "missing first-party compile row")
    require(all(hashes[role]["sha256"] == digest for role, digest in response_hashes.items()),
            "optimization response changed")
    return observed, public


def optimization_inputs(build, root, profile, observed, context=None):
    hashes = observed["artifacts"]
    config_raw = read_local(build, "sdkconfig", 1024 * 1024)
    require(dig(config_raw) == hashes["sdkconfig"], "optimization sdkconfig drift")
    config = config_values(config_raw)
    require(config == observed["config_values"], "optimization config drift")
    choice = profile_config(config, profile)
    headers = {}
    for rel in HEADER_PATHS:
        headers[rel] = header_projection(read_local(build, rel, 1024 * 1024), profile)
        require(headers[rel]["raw"]["sha256"] ==
                observed["reproducible_profile"]["generated_config_headers"][rel]["sha256"],
                "generated header differs from reproducibility observation")
    strict, public = observed_first_party(build, root, profile, hashes, context)
    return {"optimization_profile": profile, "effective_optimization": OPTIMIZATION_FLAGS[profile],
            "resolved_optimization_values": choice,
            "first_party_expanded_argv": strict,
            **({"public_first_party_argv": public} if context is not None else {}),
            "optimization_headers": headers}


def observe_optimization(build, base, sdk, root, source_id, sdk_id, profile, context=None):
    result = observe(build, base, sdk, root, source_id, sdk_id, True, optimization=profile)
    inputs = optimization_inputs(build, root, profile, result, context)
    require(optimization_inputs(build, root, profile, result, context) == inputs,
            "optimization input changed during observation")
    result.update(inputs)
    return result


def differences(a, b):
    return {k: {"size": a.get(k), "performance": b.get(k)}
            for k in sorted(set(a) | set(b))
            if k not in a or k not in b or a[k] != b[k]}


def byte_differences(a, b):
    result = differences(a, b)
    for row in result.values():
        x, y = row["size"], row["performance"]
        row["performance_minus_size_bytes"] = y["bytes"] - x["bytes"] if x and y else None
    return result


def compare(a, b, policy_source=None, context=None):
    require(a["optimization_profile"] == "size" and b["optimization_profile"] == "performance" and
            a["effective_optimization"] == "-Os" and b["effective_optimization"] == "-O2",
            "comparison optimization profile order")
    ac, bc = a["config_values"], b["config_values"]
    require(profile_config(ac, "size") == a["resolved_optimization_values"] and
            profile_config(bc, "performance") == b["resolved_optimization_values"],
            "comparison config identity")
    config_diff = differences(ac, bc)
    require(len(config_diff) <= 4096, "config difference count")
    unexpected = {k: v for k, v in config_diff.items() if k not in ALLOWED_CONFIG_DIFFERENCES}
    header_equal = all(a["optimization_headers"][k]["non_optimization_sha256"] ==
                       b["optimization_headers"][k]["non_optimization_sha256"] for k in HEADER_PATHS)
    av, bv = a["first_party_expanded_argv"], b["first_party_expanded_argv"]
    argv_equal = projected_argv_pair_matches(av, bv)
    ra, rb = a["reproducible_inputs"], b["reproducible_inputs"]
    pa, pb = a["reproducible_profile"], b["reproducible_profile"]
    same_config = not unexpected and header_equal and pa["resolved_config"] == pb["resolved_config"]
    controls = {
        ARGV_CONTROL: argv_equal,
        "same_non_optimization_config_values": same_config,
        "same_generated_specs": ra["specs/picolibc.specs"]["raw"] == rb["specs/picolibc.specs"]["raw"],
        "same_link_response_path_view": ra["toolchain/ldflags"]["path_view_sha256"] == rb["toolchain/ldflags"]["path_view_sha256"],
        "same_structural_inputs": a["structure"] == b["structure"],
        "same_source_date_epoch": pa["source_date_epoch"] == pb["source_date_epoch"] and
                                  pa["source_date_epoch_policy"] == pb["source_date_epoch_policy"],
        "same_direct_archive_inventory": set(a["component_archives"]) == set(b["component_archives"]),
    }
    policy_requested = context is not None or policy_source is not None
    policy_equal = (policy_requested and policy_source == POLICY_SOURCE and
                    policy_pair_matches(a, b, context))
    strict_equal = all(controls.values())
    policy_pass = policy_equal and all(v for k, v in controls.items() if k != ARGV_CONTROL)
    # cxxflags is expanded in the first-party comparison. Retain its raw
    # digest and diagnostic view, even if the own-root path occurs there.
    raw_diff = byte_differences(a["artifacts"], b["artifacts"])
    archive_diff = byte_differences(a["component_archives"], b["component_archives"])
    return {"status": "PASS" if (policy_pass if policy_requested else strict_equal) else "FAIL", **controls,
            "strict_single_flag_status": "PASS" if strict_equal else "FAIL",
            POLICY_CONTROL: policy_equal if policy_requested else None,
            "sdk_policy_bundle_status": ("PASS" if policy_pass else "FAIL") if policy_requested else "NOT RUN",
            "comparison_mode": "pinned_sdk_profile_bundle" if policy_requested else "strict_single_flag",
            **({"sdk_policy_source": policy_source, "public_argv_context": context} if policy_requested else {}),
            "non_optimization_generated_headers_equal": header_equal,
            "configuration_differences": config_diff, "unexpected_configuration_differences": unexpected,
            "structural_input_differences": differences(a["structure"], b["structure"]),
            "raw_artifact_differences": raw_diff, "component_archive_differences": archive_diff,
            "app_bin_performance_minus_size_bytes": b["artifacts"][PROJECT + ".bin"]["bytes"] -
                                                    a["artifacts"][PROJECT + ".bin"]["bytes"],
            "boot_bin_performance_minus_size_bytes": b["artifacts"]["bootloader/bootloader.bin"]["bytes"] -
                                                     a["artifacts"]["bootloader/bootloader.bin"]["bytes"],
            "scope": ("selected app first-party effective argv except exact pinned SDK size/performance flag bundle and marker; "
                      if policy_requested else "selected app first-party effective argv except exact optimization token and marker; ")
                     + "config, generated specs and audited outputs; not full compiler/package equivalence",
            "target_timing": "NOT RUN", "runtime_behavior": "NOT RUN",
            "signed_padded_size_gate": "NOT RUN", "profile_promotion": "NOT APPROVED"}


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source-commit", required=True)
    p.add_argument("--output", type=Path, required=True, help="fresh absolute directory")
    args = p.parse_args(argv)
    try:
        require(sys.platform == "linux", "Linux host required (use inside WSL)")
        os.environ["GIT_OPTIONAL_LOCKS"] = "0"
        env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1", IDF_COMPONENT_MANAGER="0",
                   GIT_OPTIONAL_LOCKS="0")
        value = env.get("IDF_PATH")
        require(value, "activate existing candidate SDK; IDF_PATH required")
        sdk = Path(value).resolve(strict=True)
        require(not ROOT.is_relative_to(sdk) and not sdk.is_relative_to(ROOT), "source/SDK boundary")
        env["IDF_PATH"] = str(sdk)
        source_id, sdk_id = verify_checkout(ROOT, args.source_commit), verify_checkout(sdk, CANDIDATE)
        require(sdk_id["tree"] == SDK_TREE, "pinned SDK tree mismatch")
        out = fresh_output(args.output, ROOT, sdk)
        context, policy_source = None, None
        if env.get(PUBLIC_ARGV_ENV) is not None:
            context = public_argv_context(ROOT, sdk, out, env)
            policy_source = verify_sdk_policy(sdk)
        out.mkdir(exist_ok=False)
        builds = {}
        for profile in PROFILES:
            if profile == "performance" and builds["size"]["status"] == "INTERRUPTED":
                builds[profile] = {"status": "NOT RUN", "returncode": None, "reason": "interrupted first build"}
                break
            base = out / profile
            base.mkdir(exist_ok=False)
            build = base / "esp32"
            cmd = [sys.executable, "-B", str(ROOT / "tools/build_qualification.py"),
                   "--target", "esp32", "--source-commit", args.source_commit, "--output", str(build),
                   "--reproducible", "--optimization", profile]
            print("Reproducible Picolibc app optimization", OPTIMIZATION_FLAGS[profile], flush=True)
            row = run_step("native", cmd, base, env, 14400)
            if row["status"] == "PASS":
                try:
                    row["evidence"] = observe_optimization(build, base, sdk, ROOT, source_id, sdk_id, profile, context)
                except (OSError, ValueError, KeyError, TypeError, AttributeError,
                        struct.error, subprocess.SubprocessError) as exc:
                    row["status"], row["reason"] = "FAIL", "optimization observation rejected: " + str(exc)
            builds[profile] = row
        comparison = {"status": "NOT RUN", "reason": "one or both native observations failed"}
        if all(builds[k]["status"] == "PASS" for k in PROFILES):
            try:
                comparison = compare(*(builds[k]["evidence"] for k in PROFILES),
                                     policy_source=policy_source, context=context)
            except (OSError, ValueError, KeyError, TypeError, AttributeError) as exc:
                comparison = {"status": "FAIL", "reason": str(exc)}
        for row in builds.values():
            if "evidence" in row:
                row["evidence"].pop("config_values", None)
        unchanged = False
        checkout_error = None
        try:
            unchanged = (verify_checkout(ROOT, args.source_commit) == source_id and
                         verify_checkout(sdk, CANDIDATE) == sdk_id)
        except (OSError, ValueError, subprocess.SubprocessError) as exc:
            checkout_error = str(exc)
        result = {"schema": 1, "kind": "canonical-esp32-optimization-variant-observation",
                  "status": "PASS" if unchanged and comparison["status"] == "PASS" else "FAIL",
                  "status_scope": "structural audit and bounded controlled app optimization input comparison",
                  "source_checkout": source_id, "sdk_checkout": sdk_id, "checkouts_unchanged": unchanged,
                  "builds": builds, "comparison": comparison, "LTO": "NOT RUN",
                  "LTO_reason": "pinned SDK has no supported COMPILER_LTO choice; no guessed global flags",
                  "target_timing": "NOT RUN", "runtime_behavior": "NOT RUN", "full_toolchain_package_lock": "NOT RUN",
                  "physical": "NOT RUN", "hil": "NOT RUN", "product_qualification": "NOT RUN", "flash_authorized": False}
        if checkout_error:
            result["checkout_error"] = checkout_error
        with (out / REPORT).open("x", encoding="utf-8") as f:
            json.dump(result, f, indent=2, sort_keys=True)
            f.write("\n")
        print(json.dumps({"status": result["status"], "output": str(out / REPORT)}, sort_keys=True))
        return 0 if result["status"] == "PASS" else 1
    except (OSError, ValueError, KeyError, TypeError, AttributeError,
            struct.error, subprocess.SubprocessError) as exc:
        print("optimization comparison rejected:", exc, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())

