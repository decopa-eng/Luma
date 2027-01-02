"""Compile one deliberately incorrect isolated candidate per semantic fixture."""
import argparse
from pathlib import Path
import subprocess
import tempfile

CASES = (
    ('accept_replayed_frame', 'completed.sequence <= frame_high_', 'completed.sequence < frame_high_', 4),
    ('admit_second_subscriber', 'if (subscriber_) return Status::busy;', 'if (false) return Status::busy;', 3),
    ('reuse_subscriber_generation', 'sub.generation <= subscriber_high_', 'sub.generation < subscriber_high_', 17),
    ('one_us_early', 'now - last_emit_ < period_us', 'now - last_emit_ < period_us - 1U', 9),
    ('retain_vetoed_record', 'if (!eligible) { pending_.reset();', 'if (!eligible) {', 23),
    ('retain_invalidated_record', '(void)clock(now);\n        pending_.reset();', '(void)clock(now);', 25),
    ('retain_invalid_samples', 'if (!result.ok()) { pending_.reset();', 'if (!result.ok()) {', 27),
    ('ignore_wrong_slot', 'completed.slot != slot_', '(completed.slot != slot_ && completed.slot != 10U)', 29),
    ('accept_expired_record', 'now - pending_->sampled_us >= max_age_us', 'now - pending_->sampled_us > max_age_us', 20),
    ('ignore_time_reversal', 'now < last_now_', 'now + 1U < last_now_', 31),
)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--compiler', required=True)
    parser.add_argument('--header', type=Path, required=True)
    parser.add_argument('--test', type=Path, required=True)
    parser.add_argument('--contracts', type=Path, required=True)
    parser.add_argument('--render', type=Path, required=True)
    a = parser.parse_args()
    header = a.header.read_text(encoding='utf8')
    msvc = Path(a.compiler).name.lower() in ('cl', 'cl.exe')
    for name, before, after, expected in CASES:
        assert header.count(before) == 1, name
        with tempfile.TemporaryDirectory(prefix='preview-mutant-') as tmp:
            root = Path(tmp)
            shadow = root / 'luma/render/preview_mailbox.hpp'
            shadow.parent.mkdir(parents=True)
            shadow.write_text(header.replace(before, after, 1), encoding='utf8')
            exe = root / ('probe.exe' if msvc else 'probe')
            includes = [root, a.contracts.resolve(), a.render.resolve()]
            if msvc:
                cmd = [a.compiler, '/nologo', '/std:c++20', '/O2', '/W4', '/WX', '/permissive-', '/EHs-c-', '/GR-', '/showIncludes',
                       *['/I'+str(p) for p in includes], str(a.test.resolve()), '/Fe:'+str(exe), '/Fo:'+str(root/'probe.obj')]
            else:
                depfile = root/'probe.d'
                cmd = [a.compiler, '-std=c++20', '-O1', '-Wall', '-Wextra', '-Werror', '-pedantic', '-fno-exceptions', '-fno-rtti',
                       '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-fno-pie', '-no-pie',
                       '-MMD', '-MF', str(depfile), *['-I'+str(p) for p in includes], str(a.test.resolve()), '-o', str(exe)]
            build = subprocess.run(cmd, timeout=90, cwd=root, capture_output=True, text=True)
            assert build.returncode == 0, (name, build.returncode, build.stdout, build.stderr)
            if msvc:
                trace = (build.stdout + build.stderr).replace('\\', '/').lower()
                assert shadow.resolve().as_posix().lower() in trace and a.header.resolve().as_posix().lower() not in trace, (name,trace)
            else:
                trace = depfile.read_text(encoding='utf8')
                assert shadow.resolve().as_posix() in trace and a.header.resolve().as_posix() not in trace, (name,trace)
            run = subprocess.run([str(exe)], timeout=30, capture_output=True, text=True)
            assert run.returncode==expected and run.stderr.strip()==f'assertion {expected}', (name,run.returncode,run.stderr)
            print(f'{name}: exact shadow dependency and exit {expected} PASS', flush=True)
    print(f'{len(CASES)}/{len(CASES)} independently compiled semantic mutants rejected', flush=True)

if __name__ == '__main__':
    main()
