#!/usr/bin/env python3
"""Emit one .asm per ROM bank as raw byte listings.

This is the bootstrap for a byte-matching disassembly. Every byte starts life as
`db`, so `make compare` is green from the first commit, and the work is to turn
those listings into named code WITHOUT the comparison ever going red. A decomp
that only matches at the end is a decomp you cannot trust in the middle.

Regenerating this overwrites hand-written source, so it refuses to run unless
the bank file is still untouched (marked by the GENERATED line below).
"""
import os, sys

ROM = sys.argv[1] if len(sys.argv) > 1 else 'baserom.gb'
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src')
BANK = 0x4000
MARK = '; GENERATED: raw bytes, not yet disassembled.'

data = open(ROM, 'rb').read()
if len(data) % BANK:
    sys.exit('rom is %d bytes, not a whole number of banks' % len(data))
banks = len(data) // BANK

os.makedirs(OUT, exist_ok=True)
wrote = skipped = 0
for b in range(banks):
    path = os.path.join(OUT, 'bank%02x.asm' % b)
    if os.path.exists(path):
        with open(path) as f:
            head = f.read(200)
        if MARK not in head:
            skipped += 1
            continue                      # hand-written: never clobber it
    chunk = data[b * BANK:(b + 1) * BANK]
    sect = ('SECTION "bank%02x", ROM0[$0000]' % b) if b == 0 else \
           ('SECTION "bank%02x", ROMX[$4000], BANK[$%02x]' % (b, b))
    with open(path, 'w') as f:
        f.write('%s\n%s\n\n' % (MARK, sect))
        for i in range(0, BANK, 16):
            row = chunk[i:i + 16]
            f.write('    db ' + ','.join('$%02x' % c for c in row) + '\n')
    wrote += 1

with open(os.path.join(OUT, 'rom.asm'), 'w') as f:
    f.write('; LSDj 9.4.2 -- byte-matching disassembly.\n')
    f.write('; The ROM is not in this repository; see README.\n\n')
    for b in range(banks):
        f.write('INCLUDE "src/bank%02x.asm"\n' % b)

print('%d banks written, %d hand-written banks left alone' % (wrote, skipped))
