#!/usr/bin/env python3
"""Exact runtime detections for actual scene selection and final policy."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument('--root', type=Path, required=True)
parser.add_argument('--compiler', required=True)
parser.add_argument('--start', type=int, default=0)
parser.add_argument('--end', type=int)
args = parser.parse_args()
root = args.root.resolve()
app = root / 'firmware/main'
base = root / 'firmware/components'
scene = 'luma/control/light_scene_owner.hpp'
helper = 'scene_reference_commit.hpp'
access = 'preset_catalog_access.hpp'
cases = [
    (scene, 'final-permit', 'if (auto s=permit();s!=Status::ok) return s;', 'if (auto s=permit();false && s!=Status::ok) return s;', 19),
    (scene, 'pending-stamp', 'contracts::check_expectation(p.stamp,{pending.epoch,pending.off_fence,pending.revision})!=Status::ok ||', '(false && contracts::check_expectation(p.stamp,{pending.epoch,pending.off_fence,pending.revision})!=Status::ok) ||', 27),
    (scene, 'exact-preference', 'p.preferred_brightness!=*patch.brightness || ', '', 25),
    (scene, 'exact-effect', ' || p.effect!=*patch.effect)', ')', 26),
    (scene, 'new-id-noop', 'committed_->preset=selection;', '(void)selection;', 11),
    (scene, 'ordinary-retains', 'selection=committed_->preset;', 'selection={};', 16),
    (scene, 'explicit-manual', 'return commit_impl(prepared,{});', 'return commit_at_boundary(prepared);', 14),
    (scene, 'visual-key-stable', 'prepared.effective_ == committed_->scene.effective_brightness &&', 'selection==committed_->preset && prepared.effective_ == committed_->scene.effective_brightness &&', 12),
    (scene, 'generation-filter', 'committed_->preset.generation!=generation', 'false', 36),
    (scene, 'epoch-filter', 'committed_->preset.catalog_epoch!=catalog_epoch ||', '', 70),
    (scene, 'fresh-live-fence', 'if (fresh != Status::ok) return fresh;', 'if (false && fresh != Status::ok) return fresh;', 78),
    (scene, 'protection-veto', 'if (p.protection_latched || p.terminal_fault) return Status::conflict;', '', 77),
    (helper, 'ordinary-auth', '!auth.permits(command) || ', '', 22),
    (helper, 'reference-auth', ' || !auth.permits_preset(command)', '', 19),
    (helper, 'post-policy-expiry', 'if (after>=command.expires_us) return Status::timeout;', '', 67),
    (helper, 'post-policy-clock', 'if (after<before) return Status::conflict;', '', 68),
    (access, 'ready-catalog', 'return current.ok()?scene.reported_selection(current.get()->epoch,current.get()->generation):PresetReference{};', 'return current.ok()?scene.reported_selection(current.get()->epoch,current.get()->generation):scene.last_committed_selection()->preset;', 52),
]

def run(case):
    path, name, old, new, expected = case
    original = ((base/'control/include'/path) if path==scene else (app/path)).read_text()
    if original.count(old)!=1:
        raise RuntimeError(f'{name}: mutation anchor not unique')
    with tempfile.TemporaryDirectory(prefix='luma-scene-reference-') as temp:
        work=Path(temp)
        header=work/path
        header.parent.mkdir(parents=True,exist_ok=True)
        header.write_text(original.replace(old,new))
        exe=work/'probe'
        cmd=[args.compiler,'-std=c++20','-Os','-fno-exceptions','-fno-rtti','-Wall','-Wextra','-Wconversion','-Wsign-conversion','-Werror','-pedantic','-I',str(work),'-I',str(app)]
        for component in ('contracts','control','resources','storage','domain','effects'):
            cmd+=['-I',str(base/component/'include')]
        subprocess.run(cmd+[str(app/'tests/scene_reference_commit_test.cpp'),'-o',str(exe)],check=True,timeout=90)
        result=subprocess.run([str(exe)],capture_output=True,text=True,timeout=30)
        if result.returncode!=expected or result.stderr!=f'assertion {expected}\n':
            raise RuntimeError(f'{name}: expected {expected}, got {result.returncode}: {result.stderr!r}')
        return f'{name}: exact assertion {expected}'

selected=cases[args.start:args.end]
with ThreadPoolExecutor(max_workers=2) as pool:
    for result in pool.map(run,selected):
        print(result,flush=True)
print(f'{len(selected)}/{len(selected)} exact runtime detections')
