Attempting to perform the InitializeDefaultDrives operation on the 'FileSystem' provider failed.
"""Inert one-shot worker anchor mutants: compile fully then require an assertion."""
import argparse
from pathlib import Path
import subprocess
import tempfile

MUTANTS = {
    "zero_session": ["!session_ || ",""],
    "foreign_context": ["context.session_!=session_ || ",""],
    "duplicate_context_attachment": ["context.attached_ || ",""],
    "missing_successful_destroy_value": ["!context_->destroy_taken_ || ",""],
    "foreign_detach_request": ["destroy!=destroy_work() || ",""],
    "bypass_gate_admission": [
        "const auto admission=gate.admit_worker_detach_request(destroy,now);",
        "(void)gate; const auto admission=now==0U?Status::driver_fault:Status::ok;"
    ],
    "lost_detach_request_flag": [
        "state_.fetch_or(detach_bit,std::memory_order_acq_rel)",
        "state_.fetch_or(0U,std::memory_order_acq_rel)"
    ],
    "premature_receipt_check": [
        "if (expected!=(detached|detach_bit)) return DetachResult::failure(blocked(expected));",
        ""
    ],
    "session_pointer_not_cleared": ["context_=nullptr;","/* retain pointer */"],
    "foreign_observer_ticket": [
        "if (destroy!=destroy_work()) return DetachResult::failure(fault());",
        ""
    ],
    "duplicate_detach_receipt": [
        "compare_exchange_strong(expected,receipt_taken|detach_bit,",
        "compare_exchange_strong(expected,detached|detach_bit,"
    ],
    "owner_fault_does_not_close_mailbox": ["context_->close();","(void)context_;"],
    "late_quarantine_does_not_latch": [
        "state_.fetch_or(fault_bit,std::memory_order_acq_rel);\n    }\n    [[nodiscard]] bool quarantined()",
        "if (!(before&detach_bit)) state_.fetch_or(fault_bit,std::memory_order_acq_rel);\n    }\n    [[nodiscard]] bool quarantined()"
    ],
    "false_detach_receipt": [
        "DetachResult::success(MqttWorkerDetachReceipt{destroy,true})",
        "DetachResult::success(MqttWorkerDetachReceipt{destroy,false})"
    ],
}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",required=True,type=Path)
    parser.add_argument("--compiler",required=True)
    parser.add_argument("--msvc",action="store_true")
    args=parser.parse_args()
    root=args.root.resolve(strict=True)
    header=root/"firmware/main/mqtt_retirement_worker_anchor.hpp"
    fixture=root/"firmware/main/tests/mqtt_retirement_worker_anchor_test.cpp"
    includes=[root/"firmware/main",root/"firmware/components/contracts/include",
              root/"firmware/components/network/include",root/"firmware/components/platform/include"]
    original=header.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="luma-mqtt-worker-anchor-mutants-") as temp:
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
                         "-pthread","-Wall","-Wextra","-Wconversion","-Wsign-conversion","-Werror",
                         *("-I"+str(p) for p in [work,*includes]),str(fixture),"-o",str(executable)]
            built=subprocess.run(command,cwd=work,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                                 text=True,timeout=180)
            if built.returncode:
                raise RuntimeError("fixture compilation failed:\n"+built.stdout)
            return subprocess.run([str(executable)],cwd=work,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                                  text=True,timeout=30)
        baseline=compile_and_run(original)
        if baseline.returncode or "retirement worker anchor checks" not in baseline.stdout:
            raise RuntimeError("baseline failed:\n"+baseline.stdout)
        print(baseline.stdout.strip())
        for name,(old,new) in MUTANTS.items():
            if original.count(old)!=1:
                raise RuntimeError(f"mutation anchor not unique: {name} count={original.count(old)}")
            outcome=compile_and_run(original.replace(old,new))
            if outcome.returncode!=2 or "check " not in outcome.stdout:
                raise RuntimeError(f"mutant {name} not rejected by test: {outcome.returncode} {outcome.stdout}")
            print(f"{name}: rejected ({outcome.stdout.strip()})")
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled retirement worker anchor mutants independently rejected")


if __name__=="__main__":
    main()
