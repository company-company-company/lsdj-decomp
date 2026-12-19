#!/usr/bin/env python3
"""Compile each accepted function with all folds off, with the native rebuild and
with the original Windows compiler, and compare both against the ROM and each other.
Usage: census.py OUT.json [limit] [pure|folded|all]"""
import json, sys, time
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/match'))
from match_function import compile_listing, function_bounds, function_bytes, logical_address
from verify_manifest import TRANSFORMS, rule_paths
rom = (ROOT / 'baserom.gb').read_bytes()
entries = json.load(open(ROOT / 'tools/match/functions.json'))
out, limit, which = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 0, sys.argv[3] if len(sys.argv) > 3 else 'all'
def folded(e): return any(e.get(t) for t in TRANSFORMS)
if which == 'pure': entries = [e for e in entries if not folded(e)]
if which == 'folded': entries = [e for e in entries if folded(e)]
if limit: entries = entries[:limit]
cache, rows, t0 = {}, [], time.time()
def build(e, driver):
    src = ROOT / e['source']; peep = rule_paths(ROOT, e.get('peephole', []))
    flags = tuple(e.get('flags') or [])
    key = (src, tuple(peep), flags, driver)
    if key not in cache:
        try: cache[key] = compile_listing(src, list(flags), driver, peep, *([False] * len(TRANSFORMS)))
        except BaseException as x: cache[key] = 'ERR ' + type(x).__name__ + ' ' + str(x)[:120]
    r = cache[key]
    if isinstance(r, str): return r
    try:
        _, listing, rel = r
        off = int(str(e['offset']), 0); start, _ = function_bounds(listing, e['function'])
        syms = {k: int(str(v), 0) for k, v in e.get('symbols', {}).items()}
        return function_bytes(listing, e['function'], rel, logical_address(off) - start, syms)
    except BaseException as x: return 'ERR ' + type(x).__name__ + ' ' + str(x)[:120]
for i, e in enumerate(entries):
    off = int(str(e['offset']), 0); ref = rom[off:off + e['size']]
    n, w = build(e, 'native'), build(e, 'sdcc')
    rows.append(dict(function=e['function'], size=e['size'], folded=folded(e),
        native='match' if n == ref else (n if isinstance(n, str) else 'differ'),
        original='match' if w == ref else (w if isinstance(w, str) else 'differ'),
        same=(not isinstance(n, str) and n == w)))
    if i % 20 == 0:
        print(i, len(entries), int(time.time() - t0), 's', flush=True)
        json.dump(rows, open(out, 'w'))
json.dump(rows, open(out, 'w'))
from collections import Counter
for grp in (False, True):
    g = [r for r in rows if r['folded'] == grp]
    print('folded' if grp else 'pure', len(g), 'native:', Counter(r['native'][:5] for r in g), 'original:', Counter(r['original'][:5] for r in g), 'same output:', sum(r['same'] for r in g))
