#!/usr/bin/env python3
"""Compile isolated catalog mutations and require the exact failed assertion."""
import argparse
from pathlib import Path
import subprocess
import tempfile


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--root', type=Path, required=True)
    p.add_argument('--compiler', required=True)
    args = p.parse_args()
    root = args.root.resolve()
    inc = root / 'firmware/components/contracts/include'
    source = (inc / 'luma/contracts/preset_catalog.hpp').read_text()
    mutations = [
        ('duplicate-id', 'id<=previous || id>=next', 'id<previous || id>=next', 17),
        ('no-id-advance', 'put_id(b,4,id+1U)', 'put_id(b,4,id)', 5),
        ('no-tail-clear', 'b[offset(count-1U)+k]=0', 'b[offset(count-1U)+k]=1', 11),
        ('no-id-exhaustion', ' || id==std::numeric_limits<std::uint32_t>::max()', '', 22),
        ('ignore-invalid-unused', 'if (byte) return R::failure(Status::invalid);', 'if (byte==255) return R::failure(Status::invalid);', 24),
        ('skip-replacement', 'write_payload(b,i,*staged.get());return Status::ok;', 'return Status::ok;', 14),
    ]
    for name, old, new, code in mutations:
        if source.count(old) != 1:
            raise RuntimeError(f'{name}: mutation anchor not unique')
        with tempfile.TemporaryDirectory() as tmp:
            temp = Path(tmp)
            header = temp / 'luma/contracts/preset_catalog.hpp'
            header.parent.mkdir(parents=True)
            header.write_text(source.replace(old, new))
            exe = temp / 'mutant'
            cmd = [args.compiler, '-std=c++20', '-Os', '-fno-exceptions', '-fno-rtti',
                   '-Wall', '-Wextra', '-Wconversion', '-Wsign-conversion', '-Werror',
                   '-I', str(temp), '-I', str(inc), '-I', str(root / 'simulator/include'),
                   str(root / 'tests/unit/preset_catalog_test.cpp'), '-o', str(exe)]
            subprocess.run(cmd, check=True, timeout=60)
            result = subprocess.run([str(exe)], capture_output=True, text=True, timeout=30)
            if result.returncode != code or result.stderr != f'assertion {code}\n':
                raise RuntimeError(f'{name}: {result.returncode} {result.stderr!r}, expected {code}')
            print(f'{name}: rejected at {code}')


if __name__ == '__main__':
    main()
