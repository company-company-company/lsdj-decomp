#!/usr/bin/env python3
"""How much of the ROM has been classified as code or data.

The only honest measure of a decomp in progress. `make compare` says the build
is right; this says how much of it is understood rather than transcribed.
"""
import os, re, glob
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
tot_code = tot_data = tot_raw = 0
rows = []
for f in sorted(glob.glob(os.path.join(ROOT, 'src', 'bank*.asm'))):
    src = open(f).read()
    db = sum(len(l[7:].split(',')) for l in src.split('\n') if l.startswith('    db '))
    # Each kit occupies a complete ROM bank. Its bytes are sample data even
    # when they happen to decode as valid SM83 instructions; counting it as
    # unfinished code would reproduce the exact category error this tool is
    # intended to expose.
    if re.search(r'^Kit\d+::$', src, re.MULTILINE):
        data = 0x4000
    else:
        data = sum(int(end, 16) - int(start, 16) + 1 for start, end in
                   re.findall(r'^; CLASSIFIED DATA: \$([0-9a-f]+)\.\.\$([0-9a-f]+)',
                              src, re.MULTILINE))
    code = 0 if data == 0x4000 else 0x4000 - db
    raw = db - data
    tot_code += code; tot_data += data; tot_raw += raw
    if code or raw:
        rows.append((os.path.basename(f), code, data, raw))
print('%-14s %8s %8s %8s %7s' % ('bank', 'code', 'data', 'raw', 'done'))
for n, c, d, r in rows:
    print('%-14s %8d %8d %8d %6.1f%%' %
          (n, c, d, r, 100.0 * (c + d) / 0x4000))
total = tot_code + tot_data + tot_raw
print('%-14s %8d %8d %8d %6.1f%%' %
      ('TOTAL', tot_code, tot_data, tot_raw,
       100.0 * (tot_code + tot_data) / total))
