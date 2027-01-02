"""Inert native retirement source mutants; compile then require a test assertion."""
import argparse
from pathlib import Path
import subprocess
import tempfile

MUTANTS = {
    "local_session_not_revoked": [
        "session_.retire_local();",
        "/* omitted session revocation */"
    ],
    "local_fence_not_closed": [
        "fence_.close();",
        "/* omitted fence closure */"
    ],
    "foreign_running_session": [
        "observed_running!=identity_",
        "observed_running.client!=identity_.client"
    ],
    "zero_retirement_budget": [
        "deadline<=now",
        "deadline<now"
    ],
    "deadline_inclusive": [
        "now>=deadline_",
        "now>deadline_"
    ],
    "clock_regression": [
        "if (now<last_)",
        "if (now==0 && last_!=0)"
    ],
    "session_not_drained": [
        "session_.local_retired_idle() && fence_.drained()",
        "fence_.drained()"
    ],
    "fence_not_drained": [
        "session_.local_retired_idle() && fence_.drained()",
        "session_.local_retired_idle()"
    ],
    "failed_worker_accepted": [
        "result.status!=Status::ok || result.work.session!=identity_.session",
        "result.work.session!=identity_.session"
    ],
    "foreign_worker_accepted": [
        "result.status!=Status::ok || result.work.session!=identity_.session",
        "result.status!=Status::ok"
    ],
    "wrong_phase_destroy": [
        "state_=State::callback_detach;",
        "state_=State::destroy_ready;"
    ],
    "callback_invocation_not_detached": [
        "!receipt.all_callback_invocations_returned ||",
        ""
    ],
    "native_producer_not_excluded": [
        "!receipt.native_producers_excluded ||",
        ""
    ],
    "other_api_not_excluded": [
        "!receipt.other_api_callers_excluded ||",
        ""
    ],
    "early_native_detach": [
        "state_!=State::callback_detach ||",
        ""
    ],
    "destroy_return_releases": [
        "state_=State::worker_detach;",
        "state_=State::release_ready;"
    ],
    "worker_context_not_detached": [
        "!receipt.worker_context_detached ||",
        ""
    ],
    "foreign_worker_detach": [
        "receipt.destroy_work!=work(MqttRetireStep::destroy) ||",
        ""
    ],
    "duplicate_ticket": [
        "state_=pending;",
        "(void)pending; state_=State::stop_ready;"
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
    fixture=root/"firmware/main/tests/mqtt_native_retirement_test.cpp"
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
        if baseline.returncode or "inert MQTT native retirement checks" not in baseline.stdout:
            raise RuntimeError("baseline failed:\n"+baseline.stdout)
        print(baseline.stdout.strip())
        for name,(old,new) in MUTANTS.items():
            if original.count(old)!=1:
                raise RuntimeError(f"mutation anchor not unique: {name} count={original.count(old)}")
            outcome=compile_and_run(original.replace(old,new))
            if outcome.returncode!=2 or "check " not in outcome.stdout:
                raise RuntimeError(f"mutant {name} not rejected by test: {outcome.returncode} {outcome.stdout}")
            print(f"{name}: rejected ({outcome.stdout.strip()})")
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled native retirement mutants independently rejected")

if __name__=="__main__":
    main()
