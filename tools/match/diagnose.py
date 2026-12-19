#!/usr/bin/env python3
"""One compilation, persistent diagnostic artifacts, instruction-level differences.

This is not an acceptance path. Only verify_manifest / make compare accept C.
Local branch destinations are elided solely to align diagnostic instructions;
exact byte equality is always reported separately and determines the exit code.
"""
import argparse
from collections import Counter
from difflib import SequenceMatcher
import hashlib
import json
from pathlib import Path
import re
import sys
import tempfile

from match_function import (ROOT, compile_listing, function_bounds, function_bytes,
                            logical_address, rule_bytes, rule_paths)
from verify_manifest import TRANSFORMS

sys.path.insert(0, str(ROOT / 'tools'))
from disasm import disassemble


def instruction_rows(code, base):
    return disassemble(code, 0, len(code), base, [])


def alignment_key(row, base, size):
    address, raw, text, target = row
    if target is not None and base <= target < base + size:
        if text.startswith(('jp ', 'jr ', 'call ')):
            text = re.sub(r'\$[0-9a-fA-F]{4}$', '<local>', text)
    return text


def report_difference(expected, actual, base, max_groups=8):
    left, right = instruction_rows(expected, base), instruction_rows(actual, base)
    keys_left = [alignment_key(row, base, len(expected)) for row in left]
    keys_right = [alignment_key(row, base, len(actual)) for row in right]
    matcher = SequenceMatcher(None, keys_left, keys_right, autojunk=False)
    changes = [op for op in matcher.get_opcodes() if op[0] != 'equal']
    lines = [f'exact bytes: {expected == actual}; expected {len(expected)}, compiled {len(actual)}',
             f'instruction edits: {len(changes)} groups (local branch addresses elided for alignment only)']
    first = next((i for i, pair in enumerate(zip(expected, actual)) if pair[0] != pair[1]),
                 min(len(expected), len(actual)) if expected != actual else None)
    if first is not None:
        lines.append(f'first raw-byte difference: +{first:#x} / CPU ${base + first:04x}')
    for kind, a, b, c, d in changes[:max_groups]:
        lines.append(f'\n{kind}: expected instructions {a}:{b}, compiled {c}:{d}')
        for label, rows, lo, hi in [('expected', left, a, b), ('compiled', right, c, d)]:
            lines.append('  ' + label)
            for index in range(max(0, lo - 1), min(len(rows), hi + 1)):
                address, raw, text, _ = rows[index]
                marker = '*' if lo <= index < hi else ' '
                lines.append(f'  {marker} ${address:04x} {raw.hex(" "):<9} {text}')
    # Summaries expose repeated allocation differences without dumping whole functions.
    removed, added = Counter(), Counter()
    for _, a, b, c, d in changes:
        removed.update(keys_left[a:b])
        added.update(keys_right[c:d])
    lines.extend(['\nmost frequent expected-only: ' + repr(removed.most_common(6)),
                  'most frequent compiled-only: ' + repr(added.most_common(6))])
    if expected != actual and not changes:
        lines.append('Only elided branch operands or encoding bytes differ; this is STILL a mismatch.')
    return '\n'.join(lines) + '\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('function')
    parser.add_argument('--manifest', type=Path, default=ROOT / 'tools/match/functions.json')
    parser.add_argument('--rom', type=Path, default=ROOT / 'baserom.gb')
    parser.add_argument('--replay', type=Path, help='reprint a saved diagnostic; never recompiles or accepts C')
    args = parser.parse_args()
    if not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', args.function):
        parser.error('function must be a C identifier')
    if args.replay:
        metadata = json.loads((args.replay / 'diagnostic.json').read_text())
        if metadata['function'] != args.function:
            parser.error('saved diagnostic belongs to another function')
        print('SAVED DIAGNOSTIC ONLY; not current-source verification')
        expected = (args.replay / 'expected.bin').read_bytes()
        actual = (args.replay / 'compiled.bin').read_bytes()
        print(report_difference(expected, actual, metadata['base']))
        return 0 if expected == actual else 1
    entries = json.loads(args.manifest.read_text())
    selected = [entry for entry in entries if entry['function'] == args.function]
    if len(selected) != 1:
        parser.error('function must appear exactly once in the selected manifest')
    entry = selected[0]
    source = ROOT / entry['source']
    peep = rule_paths(ROOT, entry.get('peephole', []))
    driver = entry.get('driver', 'lcc')
    if driver not in ('lcc', 'sdcc', 'native'):
        parser.error('unknown compiler driver')
    offset, size = int(str(entry['offset']), 0), int(entry['size'])
    rom = args.rom.read_bytes()
    if offset < 0 or size <= 0 or offset + size > len(rom):
        parser.error('invalid target range')
    output_root = ROOT / 'build/diagnostics'
    output_root.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix=args.function + '-', dir=output_root))
    metadata = dict(entry, base=logical_address(offset),
                    source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                    peep_sha256=hashlib.sha256(rule_bytes(peep)).hexdigest() if peep else None,
                    rom_sha256=hashlib.sha256(rom).hexdigest())
    (output / 'diagnostic.json').write_text(json.dumps(metadata, indent=2) + '\n')
    print('Diagnostic artifacts:', output, flush=True)
    symbols = {key: int(str(value), 0) for key, value in entry.get('symbols', {}).items()}
    asm, listing, rel = compile_listing(source, entry.get('flags', []), driver, peep,
                        *(bool(entry.get(key, False)) for key in TRANSFORMS), capture_dir=output,
                        symbols=symbols)
    if (hashlib.sha256(source.read_bytes()).hexdigest() != metadata['source_sha256']
            or hashlib.sha256((output / 'unit.c').read_bytes()).hexdigest() != metadata['source_sha256']
            or (peep and hashlib.sha256(rule_bytes(peep)).hexdigest() != metadata['peep_sha256'])):
        raise SystemExit('Inputs changed during diagnosis; artifacts retained but result rejected.')
    start, _ = function_bounds(listing, args.function)
    actual = function_bytes(listing, args.function, rel, logical_address(offset) - start, symbols)
    expected = rom[offset:offset + size]
    (output / 'expected.bin').write_bytes(expected)
    (output / 'compiled.bin').write_bytes(actual)
    report = report_difference(expected, actual, logical_address(offset))
    (output / 'report.txt').write_text(report)
    print(report)
    return 0 if expected == actual else 1


if __name__ == '__main__':
    raise SystemExit(main())
