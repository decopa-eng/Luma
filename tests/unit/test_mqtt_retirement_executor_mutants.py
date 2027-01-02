"""Inert one-ticket executor mutants: actual host compile and test assertion."""
import argparse
from pathlib import Path
import subprocess
import tempfile

MUTANTS = {
    "foreign_binding": [
        "work.session!=operations_.session || ",
        ""
    ],
    "missing_unregister_binding": [
        "!operations_.unregister_handler || ",
        ""
    ],
    "missing_destroy_binding": [
        " || !operations_.destroy",
        ""
    ],
    "stop_misdispatch": [
        "case MqttRetireStep::stop: return operations_.stop(operations_.context);",
        "case MqttRetireStep::stop: return operations_.unregister_handler(operations_.context);"
    ],
    "unregister_misdispatch": [
        "case MqttRetireStep::unregister_handler: return operations_.unregister_handler(operations_.context);",
        "case MqttRetireStep::unregister_handler: return operations_.destroy(operations_.context);"
    ],
    "destroy_misdispatch": [
        "case MqttRetireStep::destroy: return operations_.destroy(operations_.context);",
        "case MqttRetireStep::destroy: return operations_.stop(operations_.context);"
    ],
    "native_failure_lost": [
        "return mailbox_.complete({work,result});",
        "(void)result; return mailbox_.complete({work,Status::ok});"
    ],
    "late_transport_failure_lost": [
        "return mailbox_.complete({work,result});",
        "(void)mailbox_.complete({work,result}); return Status::ok;"
    ],
    "claim_failure_lost": [
        "if (!claimed.ok()) return claimed.status();",
        "if (!claimed.ok()) return Status::ok;"
    ]
}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",required=True,type=Path)
    parser.add_argument("--compiler",required=True)
    parser.add_argument("--msvc",action="store_true")
    args=parser.parse_args()
    root=args.root.resolve(strict=True)
    header=root/"firmware/main/mqtt_retirement_executor.hpp"
    fixture=root/"firmware/main/tests/mqtt_retirement_executor_test.cpp"
    includes=[root/"firmware/main",root/"firmware/components/contracts/include",
              root/"firmware/components/network/include",root/"firmware/components/platform/include"]
    original=header.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="luma-mqtt-executor-mutants-") as temp:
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
        if baseline.returncode or "retirement executor checks" not in baseline.stdout:
            raise RuntimeError("baseline failed:\n"+baseline.stdout)
        print(baseline.stdout.strip())
        for name,(old,new) in MUTANTS.items():
            if original.count(old)!=1:
                raise RuntimeError(f"mutation anchor not unique: {name} count={original.count(old)}")
            outcome=compile_and_run(original.replace(old,new))
            if outcome.returncode!=2 or "check " not in outcome.stdout:
                raise RuntimeError(f"mutant {name} not rejected by test: {outcome.returncode} {outcome.stdout}")
            print(f"{name}: rejected ({outcome.stdout.strip()})")
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled retirement executor mutants independently rejected")

if __name__=="__main__":
    main()
