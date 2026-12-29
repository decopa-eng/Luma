"""Inert SPSC mailbox source mutants: actual host compile and test assertion."""
import argparse
from pathlib import Path
import subprocess
import tempfile

MUTANTS = {
    "zero_session": [
        "!session_ || ",
        ""
    ],
    "foreign_session": [
        "work.session!=session_ || ",
        ""
    ],
    "out_of_order": [
        "static_cast<unsigned>(work.step)!=next_",
        "static_cast<unsigned>(work.step)==0U"
    ],
    "duplicate_step": [
        "++next_;",
        "/* leave step unchanged */"
    ],
    "close_not_latched": [
        "state_.fetch_or(closed_bit,std::memory_order_acq_rel);",
        "/* omit closure */"
    ],
    "late_completion_reopens": [
        "state_.fetch_xor(claimed^completed,std::memory_order_release)",
        "state_.exchange(completed,std::memory_order_release)"
    ],
    "foreign_completion": [
        " || result.work!=work_",
        ""
    ],
    "failure_does_not_close": [
        "copy.status!=Status::ok || ",
        ""
    ],
    "destroy_does_not_close": [
        " || copy.work.step==MqttRetireStep::destroy",
        ""
    ],
    "premature_take": [
        "auto expected=completed;",
        "auto expected=offered;"
    ],
    "poison_not_latched": [
        "state_.fetch_or(closed_bit|fault_bit,std::memory_order_acq_rel);",
        "/* omit poison */"
    ],
    "close_ignored_on_late_return": [
        "const auto old=state_.fetch_xor(claimed^completed,std::memory_order_release);\n        return flags(old)?blocked(old):Status::ok;",
        "state_.fetch_xor(claimed^completed,std::memory_order_release);\n        return Status::ok;"
    ]
}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",required=True,type=Path)
    parser.add_argument("--compiler",required=True)
    parser.add_argument("--msvc",action="store_true")
    args=parser.parse_args()
    root=args.root.resolve(strict=True)
    header=root/"firmware/main/mqtt_retirement_mailbox.hpp"
    fixture=root/"firmware/main/tests/mqtt_retirement_mailbox_test.cpp"
    includes=[root/"firmware/main",root/"firmware/components/contracts/include",
              root/"firmware/components/network/include",root/"firmware/components/platform/include"]
    original=header.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="luma-mqtt-mailbox-mutants-") as temp:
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
        if baseline.returncode or "retirement mailbox checks" not in baseline.stdout:
            raise RuntimeError("baseline failed:\n"+baseline.stdout)
        print(baseline.stdout.strip())
        for name,(old,new) in MUTANTS.items():
            if original.count(old)!=1:
                raise RuntimeError(f"mutation anchor not unique: {name} count={original.count(old)}")
            outcome=compile_and_run(original.replace(old,new))
            if outcome.returncode!=2 or "check " not in outcome.stdout:
                raise RuntimeError(f"mutant {name} not rejected by test: {outcome.returncode} {outcome.stdout}")
            print(f"{name}: rejected ({outcome.stdout.strip()})")
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled retirement mailbox mutants independently rejected")

if __name__=="__main__":
    main()
