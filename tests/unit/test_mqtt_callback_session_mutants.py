"""Inert callback-bridge source mutants; compile then require a test assertion."""
import argparse
from pathlib import Path
import subprocess
import tempfile

MUTANTS = {
    "foreign_registration": ("source!=identity_", "source.client!=identity_.client"),
    "bad_pending_kind": ("kind_==expected &&", "kind_!=Kind::none && expected!=Kind::none &&"),
    "cast_before_range_check": ("packet>0 && packet<=65535", "packet>0"),
    "packet_reuse": ("used_packets_[i]==packet", "used_packets_[i]!=packet"),
    "history_exhaustion": ("if (used_==MaxPackets) {retire_local();",
                           "if (used_==MaxPackets) {(void)invoke();retire_local();"),
    "sequence_wrap": ("if (publication_sequence_==UINT64_MAX) {retire_local();return PacketResult::failure(Status::resource_limit);}", ""),
    "incorrect_original_ticket": ("ack(PublicationTicket{identity_.session,publication_sequence_},packet_));",
                                  "ack(PublicationTicket{identity_.session,publication_sequence_+1},packet_));"),
    "unchecked_suback_grant": (" || grants[0]!=1", ""),
    "reentry_does_not_retire": ("if (call_active_) {retire_local();return Status::driver_fault;}",
                                "if (call_active_) {return Status::driver_fault;}"),
    "data_retirement_not_latched": ("if (retired()) return Receipt{Status::conflict};", ""),
}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",required=True,type=Path)
    parser.add_argument("--compiler",required=True)
    parser.add_argument("--msvc",action="store_true")
    args=parser.parse_args()
    root=args.root.resolve(strict=True)
    header=root/"firmware/main/mqtt_callback_session.hpp"
    fixture=root/"firmware/main/tests/mqtt_callback_session_test.cpp"
    includes=[root/"firmware/main",root/"firmware/components/contracts/include",
              root/"firmware/components/network/include"]
    original=header.read_text(encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="luma-mqtt-callback-mutants-") as temp:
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
        if baseline.returncode or "inert MQTT callback-session checks" not in baseline.stdout:
            raise RuntimeError("baseline failed:\n"+baseline.stdout)
        print(baseline.stdout.strip())
        for name,(old,new) in MUTANTS.items():
            if original.count(old)!=1:
                raise RuntimeError(f"mutation anchor not unique: {name} count={original.count(old)}")
            outcome=compile_and_run(original.replace(old,new))
            if outcome.returncode!=2 or "check " not in outcome.stdout:
                raise RuntimeError(f"mutant {name} not rejected by test: {outcome.returncode} {outcome.stdout}")
            print(f"{name}: rejected ({outcome.stdout.strip()})")
    print(f"{len(MUTANTS)}/{len(MUTANTS)} compiled callback-session mutants independently rejected")

if __name__=="__main__":
    main()
