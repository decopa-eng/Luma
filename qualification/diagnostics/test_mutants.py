"""Independent exact-source diagnostic candidate mutations, desktop host only."""
import argparse
from pathlib import Path
import subprocess
import tempfile

CASES = (
    ('stale_boundary','now_us - observed_us_ >= max_age_us_','now_us - observed_us_ > max_age_us_',3),
    ('stale_payload_retained','out.pacing.validity = PacingValidity::stale;',
     'out.pacing.validity = PacingValidity::stale;\n'
     '                out.pacing.counters = {high_->opportunities,high_->completed,high_->missed,high_->pending};',11),
    ('unavailable_state_ignored','transition(PacingValidity::source_unavailable,Reason::pacing_unavailable);',
     '(void)0;',7),
    ('repeat_unavailable_event','if (state_ != state) append(reason);','append(reason);',7),
    ('source_regression_accepted','''if (!coherent(s) || (high_ &&
                (s.opportunities < high_->opportunities ||
                 s.completed < high_->completed || s.missed < high_->missed)))''','if (!coherent(s))',10),
    ('wrapped_coherence','if (s.completed > s.opportunities) return false;','(void)0;',12),
    ('pending_without_opportunity','if (s.pending && remaining == 0) return false;','(void)0;',13),
    ('fault_and_pending_accepted','if (s.faulted && s.pending) return false;','(void)0;',13),
    ('unproven_source_recovery','if (state_ == PacingValidity::source_fault) return state_;','(void)0;',14),
    ('unknown_reason_admitted','default: return Status::invalid;','default: break;',15),
    ('wrong_ring_order','out.recent[i] = events_[(first_+i)%Capacity]','out.recent[i] = events_[i]',18),
    ('saturation_flag_lost','omitted_saturated_ = true;','omitted_saturated_ = false;',21),
    ('ignore_one_us_reversal','if (now_us < last_now_)','if (now_us < last_now_ && last_now_-now_us>1U)',24),
    ('invalid_configuration_ignored','if (!max_age_us_) return PacingValidity::invalid_configuration;','(void)0;',25),
)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--compiler',required=True)
    p.add_argument('--header',type=Path,required=True)
    p.add_argument('--test',type=Path,required=True)
    p.add_argument('--contracts',type=Path,required=True)
    p.add_argument('--render',type=Path,required=True)
    a=p.parse_args()
    header=a.header.read_text(encoding='utf8')
    msvc=Path(a.compiler).name.lower() in ('cl','cl.exe')
    for name,before,after,expected in CASES:
        assert header.count(before)==1,name
        with tempfile.TemporaryDirectory(prefix='diagnostic-mutant-') as tmp:
            root=Path(tmp)
            shadow=root/'diagnostic_snapshot.hpp'
            shadow.write_text(header.replace(before,after,1),encoding='utf8')
            exe=root/('probe.exe' if msvc else 'probe')
            includes=[root,a.contracts.resolve(),a.render.resolve()]
            if msvc:
                cmd=[a.compiler,'/nologo','/std:c++20','/O2','/W4','/WX','/permissive-','/EHs-c-','/GR-','/showIncludes',
                     *['/I'+str(x) for x in includes],str(a.test.resolve()),'/Fe:'+str(exe),'/Fo:'+str(root/'probe.obj')]
            else:
                depfile=root/'probe.d'
                cmd=[a.compiler,'-std=c++20','-O1','-Wall','-Wextra','-Wconversion','-Wsign-conversion','-Werror',
                     '-pedantic','-fno-exceptions','-fno-rtti','-fsanitize=address,undefined',
                     '-fno-sanitize-recover=all','-fno-pie','-no-pie','-MMD','-MF',str(depfile),
                     *['-I'+str(x) for x in includes],str(a.test.resolve()),'-o',str(exe)]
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
