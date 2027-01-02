"""Exact independently compiled timer candidate semantic mutations, desktop only."""
import argparse
from pathlib import Path
import subprocess
import tempfile

CASES = (
    ('invalid_configuration', 'rule.minute_of_day >= minutes_per_day || ', '', 34),
    ('terminal_preset_id', ' && r.id != std::numeric_limits<std::uint32_t>::max()', '', 34),
    ('ignore_monotonic_reversal', 'if (now_us < last_now_)', 'if (now_us < last_now_ && last_now_-now_us>1U)', 31),
    ('ignore_fence', 'scope_.epoch,scope_.off_fence,std::nullopt', 'scope_.epoch,view.stamp.off_fence,std::nullopt', 27),
    ('ignore_runtime_epoch', 'scope_.epoch,scope_.off_fence,std::nullopt', 'view.stamp.epoch,scope_.off_fence,std::nullopt', 28),
    ('ignore_manual_off', 'view.manual_off || view.protected_off', 'view.protected_off', 29),
    ('ignore_protection', 'view.manual_off || view.protected_off', 'view.manual_off', 30),
    ('invalid_wall_retains_previous', 'previous_.reset();\n            return {Reason::invalid_wall};', 'return {Reason::invalid_wall};', 6),
    ('ignore_elapsed_mismatch', ' || civil->wall_utc_us-before->wall != elapsed', '', 5),
    ('late_poll_accepted', 'elapsed > minute_us', 'elapsed > minute_us+1U', 10),
    ('civil_jump_accepted', ' || !adjacent(before->local,local)', '', 11),
    ('utc_boundary_ignored', '!adjacent(old_utc,new_utc) || ', '', 38),
    ('civil_fold_replay', ' && local > civil_high_', '', 15),
    ('utc_backward_replay', 'civil->wall_utc_us > wall_high_ && local > civil_high_', 'local > civil_high_', 18),
    ('ignore_manual_priority', 'view.manual_active || view.stream_active', 'view.stream_active', 20),
    ('ignore_stream_priority', 'view.manual_active || view.stream_active', 'view.manual_active', 21),
    ('ignore_normal_admission', '!view.normal_allowed || ', '', 22),
    ('lease_inclusive_expiry', 'now_us >= view.lease_until_us', 'now_us > view.lease_until_us', 23),
    ('stale_catalog_accepted', ' || *view.live_reference != rule_.reference', '', 25),
    ('missing_catalog_accepted', '!view.live_reference || *view.live_reference != rule_.reference', 'view.live_reference && *view.live_reference != rule_.reference', 26),
    ('same_minute_reprocessed', 'if (new_utc == old_utc && local == before->local) return {Reason::same_minute};', '(void)0;', 3),
    ('stale_revision_observation', 'rule_.reference,view.stamp,now_us', 'rule_.reference,scope_,now_us', 33),
    ('civil_product_wrap', 'return contracts::checked_mul(c.serial_day,minutes_per_day,base) &&\n               contracts::checked_add', 'base=c.serial_day*minutes_per_day;\n        return contracts::checked_add', 7),
)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--compiler',required=True)
    p.add_argument('--header',type=Path,required=True)
    p.add_argument('--test',type=Path,required=True)
    p.add_argument('--contracts',type=Path,required=True)
    p.add_argument('--simulator',type=Path,required=True)
    a=p.parse_args()
    header=a.header.read_text(encoding='utf8')
    msvc=Path(a.compiler).name.lower() in ('cl','cl.exe')
    for name,before,after,expected in CASES:
        assert header.count(before)==1,name
        with tempfile.TemporaryDirectory(prefix='timer-mutant-') as tmp:
            root=Path(tmp)
            shadow=root/'daily_timer_candidate.hpp'
            shadow.write_text(header.replace(before,after,1),encoding='utf8')
            exe=root/('probe.exe' if msvc else 'probe')
            includes=[root,a.contracts.resolve(),a.simulator.resolve()]
            if msvc:
                cmd=[a.compiler,'/nologo','/std:c++20','/O2','/W4','/WX','/permissive-','/EHs-c-','/GR-','/showIncludes',
                     *['/I'+str(x) for x in includes],str(a.test.resolve()),'/Fe:'+str(exe),'/Fo:'+str(root/'probe.obj')]
            else:
                depfile=root/'probe.d'
                cmd=[a.compiler,'-std=c++20','-O1','-Wall','-Wextra','-Wconversion','-Wsign-conversion','-Werror',
                     '-pedantic','-fno-exceptions','-fno-rtti','-fsanitize=address,undefined','-fno-sanitize-recover=all',
                     '-fno-pie','-no-pie','-MMD','-MF',str(depfile),*['-I'+str(x) for x in includes],str(a.test.resolve()),'-o',str(exe)]
            build=subprocess.run(cmd,cwd=root,timeout=120,capture_output=True,text=True)
            assert build.returncode==0,(name,build.returncode,build.stdout,build.stderr)
            if msvc:
                trace=(build.stdout+build.stderr).replace('\\','/').lower()
                assert shadow.resolve().as_posix().lower() in trace and a.header.resolve().as_posix().lower() not in trace,(name,trace)
            else:
                trace=depfile.read_text(encoding='utf8')
                assert shadow.resolve().as_posix() in trace and a.header.resolve().as_posix() not in trace,(name,trace)
            run=subprocess.run([str(exe)],cwd=root,timeout=30,capture_output=True,text=True)
            assert run.returncode==expected and run.stderr.strip()==f'assertion {expected}',(name,run.returncode,run.stdout,run.stderr)
            print(f'{name}: exact shadow dependency and exit {expected} PASS',flush=True)
    print(f'{len(CASES)} independently compiled semantic mutants rejected',flush=True)

if __name__=='__main__':
    main()
