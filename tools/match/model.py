"""One model of LSDj's compiler, applied the same way to every function.

LSDj was built with GBDK 2.95 (SDCC 2.2.1) plus an optimiser that tracks
register contents. The model is: the compiler patched as described in
docs/PROVENANCE.md, then the rules in lsdj.peep and the passes of peep.py in
a fixed order. Nothing here is selected per function. The only per-function
input is a `lsdj-alloc(Function): ...` comment in a C source, which is passed
to the compiler's register allocator (six functions; see docs/compiler-model.md).

The rule file, the passes and this pipeline come from gmoben/lsdj-decompiled
(MIT); see docs/PROVENANCE.md.
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import peep

HERE = Path(__file__).resolve().parent
RULE_FILE = HERE / 'lsdj.peep'
STOCK_MARK = re.compile(r'@stock-rules\b')
ALLOC_MARK = re.compile(r'lsdj-alloc\((\w+)\):\s*([^*\n]*)')
_RULES = None


def rules():
    global _RULES
    if _RULES is None:
        _RULES = peep.parse_rules(RULE_FILE.read_text())
    return _RULES


def alloc_directives(source: str) -> str:
    """The LSDJ_ALLOC value for a unit's `lsdj-alloc(...)` comments."""
    out = []
    for func, specs in ALLOC_MARK.findall(source):
        out += [f'{func}:{spec}' for spec in specs.split()]
    return ' '.join(out)


def trim_to_function(asm: str, func: str) -> str:
    """Drop every other function body, so the passes see one function."""
    out, skip = [], False
    for line in asm.splitlines():
        match = re.match(r'^___(\w+?)_(start|end):', line)
        if match and match.group(1) != func:
            skip = match.group(2) == 'start'
            continue
        if not skip:
            out.append(line)
    return '\n'.join(out) + '\n'


def optimise(asm: str, stock: bool = False) -> str:
    """The compiler model's post-codegen stage, in its one fixed order."""
    lines = asm.splitlines()
    if stock:                      # GBDK's own library units: stock rules only
        lines, _ = peep.gb_cmp16(lines, zero=True)
        return '\n'.join(lines) + '\n'
    lines, _ = peep.inline_asm_hl(lines)
    lines, _ = peep.ifx_word_hl(lines)
    lines, _ = peep.gb_cmp16(lines)
    lines, _ = peep.apply(rules(), lines)
    targets = peep.referenced_labels(lines)
    lines, _ = peep.switch_chain(lines, targets)
    for step in (peep.track_hram, peep.track_a, peep.track_e, peep.track_d,
                 peep.track_const, peep.track_de, peep.dead_stores,
                 peep.dead_mem_stores, peep.dead_hl_steps):
        lines, _ = step(lines, targets)
    lines, _ = peep.chained_bitwise(lines)
    return '\n'.join(lines) + '\n'


def run(tool: Path, args: list[str], cwd: Path, env: dict[str, str]) -> None:
    proc = subprocess.run([str(tool), *args], cwd=cwd, env=env,
                          capture_output=True, text=True, errors='replace')
    if proc.returncode:
        sys.stderr.write(proc.stdout + proc.stderr)
        raise SystemExit(proc.returncode)


def compile_function(work: Path, bin_dir: Path, c_path: Path, func: str,
                     include_dirs: tuple[Path, ...] = ()) -> tuple[str, str, str]:
    """C -> asm -> model -> object. Returns (asm, listing, object) text."""
    source = c_path.read_text(errors='replace')
    env = dict(os.environ, LSDJ_NONBANKED='1')
    directives = alloc_directives(source)
    if directives:
        env['LSDJ_ALLOC'] = directives
    else:
        env.pop('LSDJ_ALLOC', None)
    shutil.copyfile(c_path, work / 'unit.c')
    for folder in include_dirs:
        for header in folder.glob('*.h'):
            shutil.copyfile(header, work / header.name)
    run(bin_dir / 'sdcpp', ['-Wall', '-lang-c++', '-DSDCC=1', '-DSDCC_PORT=gbz80',
                            '-DSDCC_PLAT=gb', '-DGB=1', '-DGAMEBOY=1', '-DINT_16_BITS',
                            '-D__LCC__', '-I.', 'unit.c', 'unit.i'], work, env)
    run(bin_dir / 'sdcc', ['-mgbz80', '--c1mode', 'unit.i', 'unit.asm'], work, env)
    asm_path = work / 'unit.asm'
    asm = trim_to_function(asm_path.read_text(errors='replace'), func)
    asm_path.write_text(optimise(asm, stock=bool(STOCK_MARK.search(source))))
    run(bin_dir / 'as-gbz80', ['-g', '-l', '-o', 'unit.o', 'unit.asm'], work, env)
    return tuple((work / name).read_text(errors='replace')
                 for name in ('unit.asm', 'unit.lst', 'unit.o'))
