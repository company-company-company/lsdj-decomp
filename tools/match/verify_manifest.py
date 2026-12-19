#!/usr/bin/env python3
"""Verify every manifest function, reusing identical compilation within a run."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

from match_function import (compile_listing, function_bounds, function_bytes,
                            logical_address, rule_paths, write_verified_include)

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_MANIFEST = ROOT / "tools/match/functions.json"
TRANSFORMS = ('fold_constant_stores', 'fold_conditional_trampolines',
              'fold_conditional_hl_reloads', 'fold_conditional_a_reloads',
              'fold_local_reloads', 'fold_zero_test_reloads',
              'fold_dead_byte_reloads', 'fold_stack_hram_reloads',
              'fold_transfer_reloads', 'fold_wram_reloads',
              'fold_register_reloads', 'fold_dead_saves', 'fold_stack_updates',
              'fold_stack_forwards', 'fold_cleanup_reloads', 'fold_stack_index_reloads',
              'fold_dead_wram_stores', 'fold_selective_register_reloads',
              'fold_selective_stack_forwards', 'fold_guarded_hram_reloads',
              'fold_indexed_hram_reloads', 'fold_indexed_stack_reloads',
              'fold_assignment_register_reloads', 'fold_selective_zero_test_reloads',
              'fold_store_zero_tests', 'fold_relative_skip_trampolines',
              'fold_adjacent_stack_decrements', 'fold_stack_register_tests',
              'fold_stack_call_saves', 'fold_unsigned_word_limits',
              'fold_register_layout', 'fold_private_reloads')


def verify_entries(entries, rom: bytes, output_dir: Path | None = None,
                   root: Path = ROOT, use_cache: bool = True) -> tuple[int, int]:
    """Return (matched bytes, translation-unit builds); never cache across runs.

    Linking, length checks and ROM comparisons always run for every entry.
    Preprocessor directives or unfamiliar flags disable compilation reuse,
    since their external dependencies are not tracked here.
    """
    if not isinstance(entries, list) or not entries:
        raise ValueError('manifest must be a non-empty JSON array')
    prepared, names, ranges = [], set(), []
    for entry in entries:
        name = entry['function']
        offset, size = int(str(entry['offset']), 0), int(entry['size'])
        if not re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', name):
            raise ValueError(f'invalid function name {name!r}')
        if name in names:
            raise ValueError(f'duplicate function {name!r}')
        if size <= 0 or offset < 0 or offset + size > len(rom):
            raise ValueError(f'invalid ROM range for {name!r}')
        for low, high, other in ranges:
            if offset < high and low < offset + size:
                raise ValueError(f'{name!r} overlaps {other!r}')
        symbols = {symbol: int(str(address), 0)
                   for symbol, address in entry.get('symbols', {}).items()}
        if any(not symbol or not 0 <= address <= 0xffff
               for symbol, address in symbols.items()):
            raise ValueError(f'invalid external symbol for {name!r}')
        flags = tuple(entry.get('flags', []))
        if not all(isinstance(flag, str) for flag in flags):
            raise ValueError(f'invalid compiler flags for {name!r}')
        driver = entry.get('driver', 'lcc')
        if driver not in ('lcc', 'sdcc', 'native'):
            raise ValueError(f'invalid compiler driver for {name!r}')
        source = root / entry['source']
        peephole = rule_paths(root, entry.get('peephole', []))
        folds = tuple(bool(entry.get(option, False)) for option in TRANSFORMS)
        prepared.append((name, offset, size, symbols, source, peephole, flags, folds, driver))
        names.add(name)
        ranges.append((offset, offset + size, name))

    inputs, cache = {}, {}

    def snapshot(path):
        contents = path.read_bytes()
        if path in inputs and contents != inputs[path]:
            raise ValueError(f'input changed during verification: {path}')
        inputs[path] = contents
        return contents

    total = compilations = 0
    for name, offset, size, symbols, source, peephole, flags, folds, driver in prepared:
        source_bytes = snapshot(source)
        peep_bytes = tuple(snapshot(path) for path in peephole)
        key = (source, source_bytes, peephole, peep_bytes, flags, folds, driver)
        options = {}
        if any(folds[TRANSFORMS.index(name)] for name in
               ('fold_stack_hram_reloads', 'fold_wram_reloads', 'fold_dead_wram_stores',
                'fold_guarded_hram_reloads',
                'fold_indexed_hram_reloads', 'fold_indexed_stack_reloads',
                'fold_unsigned_word_limits', 'fold_private_reloads')):
            key += (tuple(sorted(symbols.items())),)
            options['symbols'] = symbols
        known_flag = '-Wf--nogcse' if driver == 'lcc' else '--nogcse'
        reusable = (use_cache and b'#' not in source_bytes
                    and all(flag == known_flag for flag in flags))
        result = cache.get(key) if reusable else None
        if result is None:
            result = compile_listing(source, list(flags), driver, peephole, *folds, **options)
            compilations += 1
            snapshot(source)
            for path in peephole:
                snapshot(path)
            if reusable:
                cache[key] = result
        _, listing, rel = result
        start, _ = function_bounds(listing, name)
        code = function_bytes(listing, name, rel, logical_address(offset) - start, symbols)
        if len(code) != size:
            raise ValueError(f'{name} manifest size {size} != compiled size {len(code)}')
        expected = rom[offset:offset + size]
        if code != expected:
            raise ValueError(f'{name} differs at ROM offset {offset:#x}\n'
                             f'compiled: {code.hex(" ")}\nreference: {expected.hex(" ")}')
        if output_dir is not None:
            write_verified_include(output_dir / f'{name}.inc', code)
        print(f'MATCH {name:<20} {size:>4} bytes @ 0x{offset:06x}', flush=True)
        total += size
    for path in inputs:
        snapshot(path)
    print(f'==> {len(entries)} functions / {total} bytes exact', flush=True)
    print(f'==> {compilations} serial translation-unit builds (per-run reuse only)', flush=True)
    return total, compilations


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument('--manifest', type=Path, default=DEFAULT_MANIFEST)
    parser.add_argument('--rom', type=Path, default=ROOT / 'baserom.gb')
    parser.add_argument('--output-dir', type=Path)
    parser.add_argument('--no-cache', action='store_true', help='compile independently for every entry')
    args = parser.parse_args()
    manifest = args.manifest.read_bytes()
    rom = args.rom.read_bytes()
    try:
        verify_entries(json.loads(manifest), rom, args.output_dir, use_cache=not args.no_cache)
        if args.manifest.read_bytes() != manifest or args.rom.read_bytes() != rom:
            raise ValueError('manifest or ROM changed during verification')
    except (KeyError, TypeError, ValueError) as error:
        parser.error(str(error))


if __name__ == '__main__':
    main()
