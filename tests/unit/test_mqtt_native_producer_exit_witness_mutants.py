"""Compile one mutation at a time; require explicit assertion rejection, not a crash."""
import argparse
from pathlib import Path
import subprocess
import tempfile


# Each change is deliberately local and independently tested. These controls
# cover portable value/stage checks, not provenance of native SDK callbacks,
# scheduler timing, or C++ memory-order adequacy on weakly ordered targets.
MUTANTS = {
    "zero_session": ["state_(session!=0U && slot_count>=2", "state_(slot_count>=2"],
    "reserved_slot_zero": ["slot>=1 && slot<slot_count", "slot>=0 && slot<slot_count"],
    "out_of_range_slot": ["slot>=1 && slot<slot_count", "slot>=1 && slot<=slot_count"],
    "foreign_prepare_session": ["session!=session_ || actual_task==0U", "actual_task==0U"],
    "zero_prepare_task": ["actual_task==0U || index!=slot_", "index!=slot_"],
    "wrong_prepare_index": ["actual_task==0U || index!=slot_", "actual_task==0U"],
    "occupied_previous_pointer": ["previous_pointer_value!=0U", "previous_pointer_value==1U"],
    "foreign_install_registration": ["expected!=prepared || installed!=registration_", "expected!=prepared || installed.context==0U"],
    "wrong_setter_task": ["actual_task!=registration_.task", "actual_task==0U"],
    "wrong_setter_index": ["actual_setter_index!=registration_.slot", "actual_setter_index<0"],
    "wrong_pointer_readback": ["pointer_readback!=registration_.context", "pointer_readback==1U"],
    "duplicate_binding_receipt": ["transition(expected,binding_taken)", "transition(expected,bound)"],
    "foreign_arm_registration": ["expected!=binding_taken || installed!=registration_", "expected!=binding_taken || installed.context==0U"],
    "wrong_stop_session": ["stop_session!=session_", "stop_session==0U"],
    "arm_without_binding_receipt": ["expected!=binding_taken || installed!=registration_", "(expected!=binding_taken && expected!=bound) || installed!=registration_"],
    "premature_native_callback": ["expected!=armed || actual_index!=registration_.slot", "(expected!=armed && expected!=binding_taken) || actual_index!=registration_.slot"],
    "wrong_callback_index": ["actual_index!=registration_.slot", "actual_index<0"],
    "wrong_callback_value": ["actual_value!=registration_.context", "actual_value==0U"],
    "duplicate_native_callback": ["expected!=armed || actual_index!=registration_.slot", "(expected!=armed && expected!=acknowledged) || actual_index!=registration_.slot"],
    "foreign_receipt_observer": ["installed!=registration_) return {fail(),{}};", "installed.context==0U) return {fail(),{}};"],
    "premature_exit_receipt": ["if (expected==armed) return {Status::pending,{}};", "if (expected==armed && state_.load(std::memory_order_acquire)!=armed) return {Status::pending,{}};"],
    "duplicate_exit_receipt": ["transition(expected,taken)", "transition(expected,acknowledged)"],
    "late_quarantine_does_not_latch": ["state_.fetch_or(fault_bit,std::memory_order_acq_rel);", "if (state_.load(std::memory_order_acquire)!=acknowledged) state_.fetch_or(fault_bit,std::memory_order_acq_rel);"],
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path)
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--msvc", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    header = root / "firmware/main/mqtt_native_producer_exit_witness.hpp"
    fixture = root / "firmware/main/tests/mqtt_native_producer_exit_witness_test.cpp"
    original = header.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="luma-mqtt-producer-witness-mutants-") as temp:
        work = Path(temp).resolve()
        executable = work / ("fixture.exe" if args.msvc else "fixture")

        def compile_and_run(content):
            (work / header.name).write_text(content, encoding="utf-8")
            if args.msvc:
                command = [args.compiler, "/nologo", "/std:c++20", "/O2", "/W4", "/WX",
                           "/EHs-c-", "/GR-", "/D_HAS_EXCEPTIONS=0",
                           "/I" + str(work), "/I" + str(header.parent), str(fixture),
                           "/Fe:" + str(executable)]
            else:
                command = [args.compiler, "-std=c++20", "-Os", "-fno-exceptions", "-fno-rtti",
                           "-pthread", "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion",
                           "-Werror", "-I" + str(work), "-I" + str(header.parent), str(fixture),
                           "-o", str(executable)]
            built = subprocess.run(command, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                   text=True, timeout=180)
            if built.returncode:
                raise RuntimeError("fixture compilation failed:\n" + built.stdout)
            return subprocess.run([str(executable)], cwd=work, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, text=True, timeout=30)

        baseline = compile_and_run(original)
        if baseline.returncode or "MQTT portable producer-exit witness tests passed" not in baseline.stdout:
            raise RuntimeError("baseline failed:\n" + baseline.stdout)
        print(baseline.stdout.strip(), flush=True)
        for name, (old, new) in MUTANTS.items():
            if original.count(old) != 1:
                raise RuntimeError(f"mutation anchor not unique: {name} count={original.count(old)}")
            outcome = compile_and_run(original.replace(old, new))
            if outcome.returncode != 2 or "witness check" not in outcome.stdout:
                raise RuntimeError(f"mutant {name} not rejected by assertion: "
                                   f"{outcome.returncode} {outcome.stdout}")
            print(f"{name}: rejected ({outcome.stdout.strip()})", flush=True)
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled producer-exit witness mutants independently rejected")


if __name__ == "__main__":
    main()
