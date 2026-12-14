"""Exact-exit negative probes for the stable runtime supervisor."""
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(sys.argv[1]).resolve()
COMPILER = sys.argv[2]
APP = ROOT / 'firmware/main'
H = 'runtime_root.hpp'
CASES = [
    (H, 'if (owner_ || protection_.load', 'if (protection_.load', 28),
    (H, 'budget_.reserve(c.envelope,now,expires)', 'budget_.reserve(*cost.get(),now,expires)', 5),
    (H, 'destroy_graph();return release_charge(Status::ok);', 'auto r=release_charge(Status::ok);destroy_graph();return r;', 30),
    (H, 'charge_.reset();domain_.release(this);return result;', 'charge_.reset();return result;', 5),
    (H, ' || c.peer.transport!=peer_.transport', '', 8),
    (H, ' ||\n                c.peer.session!=peer_.session', '', 57),
    (H, ' || c.peer.principal!=peer_.principal', '', 58),
    (H, ' || g.pending->local_session!=session', ' || (static_cast<void>(session),false)', 59),
    (H, 'g.pending_startable=false;\n        const auto s=g.control->start_local', 'const auto s=g.control->start_local', 15),
    (H, 'r.status==Status::ok && !r.duplicate', 'r.status==Status::ok', 24),
    ('maintenance_interlock.hpp', 'return native_.verify_audio_unbound(g.lease,g.token);', 'return Status::ok;', 15),
    (H, 'g.pending_startable=false;close_gate();cleanup_pending(g);', 'g.pending_startable=false;cleanup_pending(g);', 27),
    (H, ' || g.safety.verify_quiescent(g.epoch)!=Status::ok', '', 63),
    (H, ' || now>=g.retire_deadline', '', 74),
    (H, 'g.control->protect();close_gate();return s;} // ambiguous native attach', 'g.control->protect();close_gate();destroy_graph();return release_charge(s);} // ambiguous native attach', 68),
    (H, 'Ledger,PresetReferences>;', 'Ledger,false>;', 130),
    (H, 'return graph_->control->reported_selection(epoch,generation);', '(void)epoch;(void)generation;const auto h=graph_->control->last_committed_selection();return h?h->preset:contracts::PresetReference{};', 147),
    (H, 'if (g.effect_key!=key) g.effect_origin_us=committed_at;', 'g.effect_origin_us=committed_at;', 143),
]
selected = CASES[int(sys.argv[3]):int(sys.argv[4])] if len(sys.argv)==5 else CASES
for header, old, new, expected in selected:
    original = (APP/header).read_text()
    if original.count(old)!=1:
        raise AssertionError(f'missing/ambiguous anchor: {old}')
    with tempfile.TemporaryDirectory(prefix='luma-root-mutant-') as tmp:
        work = pathlib.Path(tmp)
        for p in APP.glob('*.hpp'):
            (work/p.name).write_bytes(p.read_bytes())
        (work/header).write_text(original.replace(old,new,1))
        binary = work/'probe'
        cmd = [COMPILER,'-std=c++20','-Os','-fno-exceptions','-fno-rtti','-Wall','-Wextra','-Wconversion','-Wsign-conversion','-Werror',
               '-fsanitize=undefined','-fno-sanitize-recover=all','-pthread','-I',str(work),'-I',str(APP)]
        for module in ('contracts','resources','control','platform','render','audio_dsp','domain','effects','storage'):
            cmd.extend(['-I',str(ROOT/'firmware/components'/module/'include')])
        cmd.extend([str(APP/'tests/runtime_root_test.cpp'),'-o',str(binary)])
        subprocess.run(cmd,check=True,timeout=40)
        result = subprocess.run([str(binary)],capture_output=True,text=True,timeout=15)
        if result.returncode!=expected or result.stderr.strip()!=f'assertion {expected}':
            raise AssertionError(f'{old}: expected {expected}, got {result.returncode}: {result.stderr}')
        print(f'{header}: {old!r} rejected at {expected}',flush=True)
