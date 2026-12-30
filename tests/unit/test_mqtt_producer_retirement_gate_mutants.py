"""Typed producer retirement gate mutants; real compilation and assertion reject required."""
import argparse
from pathlib import Path
import subprocess
import tempfile

MUTANTS = {
    "wrong_producer_session": [
        "producer_registration_.session!=identity_.session ||",
        "producer_registration_.session==0U ||"
    ],
    "skip_gate_owned_arm": [
        "producer_witness_->arm_for_stop(producer_registration_,identity_.session)!=MqttProducerExitStatus::ok",
        "producer_registration_.session==0U"
    ],
    "legacy_assertion_bypasses_typed": [
        "producer_witness_ || state_!=State::callback_detach ||",
        "state_!=State::callback_detach ||"
    ],
    "typed_receipt_before_phase": [
        "State::callback_detach!=state_ ||",
        ""
    ],
    "typed_foreign_unregister": [
        "State::callback_detach!=state_ ||\n            unregister_work!=work(MqttRetireStep::unregister_handler) ||",
        "State::callback_detach!=state_ ||\n            unregister_work.session==0U ||"
    ],
    "missing_callback_exclusion": [
        "!callbacks_returned ||",
        "(callbacks_returned && !producer_witness_) ||"
    ],
    "missing_api_exclusion": [
        "!api_callers_excluded ||",
        "(api_callers_excluded && !producer_witness_) ||"
    ],
    "pending_ack_releases_destroy": [
        "if (observation.status==MqttProducerExitStatus::pending) return Status::busy;",
        "if (observation.status==MqttProducerExitStatus::pending) {state_=State::destroy_ready;return Status::ok;}"
    ],
    "ignore_late_fault_at_release": [
        "return state_==State::release_ready && (!producer_witness_ || !producer_witness_->quarantined());",
        "return state_==State::release_ready;"
    ],
    "ignore_late_fault_at_poll": [
        "if (state_!=State::quarantined && producer_witness_ && producer_witness_->quarantined())",
        "if (state_!=State::quarantined && producer_witness_ && producer_registration_.session==0U)"
    ],
    "active_fault_skips_local_revocation": [
        "revoke_local();\n        if (producer_witness_) producer_witness_->quarantine();",
        "if (producer_witness_) producer_witness_->quarantine();"
    ],
    "omit_witness_quarantine": [
        "if (producer_witness_) producer_witness_->quarantine();",
        "/* omitted witness quarantine */"
    ]
}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",required=True,type=Path)
    parser.add_argument("--compiler",required=True)
    parser.add_argument("--msvc",action="store_true")
    args=parser.parse_args()
    root=args.root.resolve(strict=True)
    header=root/"firmware/main/mqtt_native_retirement.hpp"
    fixture=root/"firmware/main/tests/mqtt_producer_retirement_gate_test.cpp"
    includes=[root/"firmware/main",root/"firmware/components/contracts/include",
              root/"firmware/components/network/include",root/"firmware/components/platform/include"]
    original=header.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="luma-mqtt-retirement-mutants-") as temp:
        work=Path(temp).resolve()
        executable=work/("fixture.exe" if args.msvc else "fixture")
        def compile_and_run(content):
            (work/header.name).write_text(content,encoding="utf-8")
            if args.msvc:
                command=[args.compiler,"/nologo","/std:c++20","/O2","/W4","/WX",
                         "/EHs-c-","/GR-","/D_HAS_EXCEPTIONS=0",
                         *("/I"+str(p) for p in [work,*includes]),str(fixture),"/Fe:"+str(executable)]
            else:
                command=[args.compiler,"-std=c++20","-Os","-fno-exceptions","-fno-rtti",
                         "-Wall","-Wextra","-Wconversion","-Wsign-conversion","-Werror",
                         *("-I"+str(p) for p in [work,*includes]),str(fixture),"-o",str(executable)]
            built=subprocess.run(command,cwd=work,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                                 text=True,timeout=180)
            if built.returncode:
                raise RuntimeError("fixture compilation failed:\n"+built.stdout)
            return subprocess.run([str(executable)],cwd=work,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                                  text=True,timeout=30)
        baseline=compile_and_run(original)
        if baseline.returncode or "typed producer retirement gate checks" not in baseline.stdout:
            raise RuntimeError("baseline failed:\n"+baseline.stdout)
        print(baseline.stdout.strip())
        for name,(old,new) in MUTANTS.items():
            if original.count(old)!=1:
                raise RuntimeError(f"mutation anchor not unique: {name} count={original.count(old)}")
            outcome=compile_and_run(original.replace(old,new))
            if outcome.returncode!=2 or "check " not in outcome.stdout:
                raise RuntimeError(f"mutant {name} not rejected by test: {outcome.returncode} {outcome.stdout}")
            print(f"{name}: rejected ({outcome.stdout.strip()})")
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled typed producer retirement gate mutants independently rejected")

if __name__=="__main__":
    main()

