"""Exact-exit checks for capture restart, proof lifetime and admission."""
import pathlib
import subprocess
import sys
import tempfile

root = pathlib.Path(sys.argv[1]).resolve()
compiler = sys.argv[2]
app = root / 'firmware/main'
mutants = [
    ('maintenance_interlock.hpp', 'legacy consent bypass', 'if constexpr (restartable) return Status::unsupported;', '', 4),
    ('maintenance_interlock.hpp', 'missing consent', 'if (!consent || !g.consent_generation || now>=g.expires_us)', 'if ((void)consent,!g.consent_generation || now>=g.expires_us)', 5),
    ('maintenance_interlock.hpp', 'expired grant', ' || now>=g.expires_us', ' || (static_cast<void>(now),false)', 6),
    ('maintenance_interlock.hpp', 'consent replay', 'g.consent_generation<=last_consent_', 'false', 21),
    ('maintenance_interlock.hpp', 'held release proof', 'if (stopping_ && verify_audio_stopped(epoch_)!=Status::ok)', 'if (false)', 22),
    ('maintenance_interlock.hpp', 'wrong stop token', 'if (!audio_bound_ || token!=audio_)', 'if (!audio_bound_ || (static_cast<void>(token),false))', 12),
    ('restartable_audio_port.hpp', 'reader detach proof', 'return native_.verify_audio_readers_detached(t);', 'return Status::ok;', 17),
    ('restartable_audio_port.hpp', 'retain old ingress', 'ingress_.reset(); released_=true;', 'released_=true;', 24),
    ('runtime_scheduler.hpp', 'resident storage', 'constexpr auto resident=Safety::resident_audio_bytes();', 'constexpr auto resident=std::size_t{0};', 1),
    ('runtime_scheduler.hpp', 'expired during start', 's==Status::ok && last_>=grant.expires_us', 'false', 52),
    ('maintenance_interlock.hpp', 'start mute ignored', 'if (!native_.capture_healthy())', 'if (false)', 55),
    ('maintenance_interlock.hpp', 'restart minimum credits', 'if (minimum.bytes<required.get()->bytes || minimum.cycles<required.get()->cycles) return Status::resource_limit;\n        if (auto s=issuer_.bind(g.lease', 'if (false) return Status::resource_limit;\n        if (auto s=issuer_.bind(g.lease', 38),
    ('maintenance_interlock.hpp', 'cutoff veto', '!fault_ && !cutoff_requested_ && token==audio_', '!fault_ && token==audio_', 58),
]
for relative, name, old, new, expected in mutants:
    original = (app / relative).read_text()
    assert original.count(old) == 1, name
    with tempfile.TemporaryDirectory() as temp:
        tmp = pathlib.Path(temp)
        for p in app.glob('*.hpp'):
            (tmp / p.name).write_bytes(p.read_bytes())
        (tmp / relative).write_text(original.replace(old, new, 1))
        binary = tmp / 'test'
        subprocess.run([compiler, '-std=c++20', '-Os', '-fno-exceptions', '-fno-rtti', '-Wall', '-Wextra', '-Wconversion', '-Wsign-conversion', '-Werror', '-pthread', '-I', str(tmp), '-I', str(app), *[arg for module in ('contracts','platform','audio_dsp','resources','render') for arg in ('-I',str(root / 'firmware/components' / module / 'include'))], str(app / 'tests/audio_restart_test.cpp'), '-o', str(binary)], check=True)
        result = subprocess.run([str(binary)], timeout=15, stdout=subprocess.DEVNULL)
        if result.returncode != expected:
            raise SystemExit(f'{name}: expected {expected}, got {result.returncode}')
        print(f'{name}: rejected at {expected}', flush=True)
