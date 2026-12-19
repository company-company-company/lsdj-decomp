#!/usr/bin/env python3
"""Find conservative literal-bank calls reached in one ROM bank.

This intentionally recognises only the two concrete MBC5 idioms already seen
in LSDj. It does not infer values through arbitrary register flow. Missing an
edge costs coverage; inventing one can permanently misclassify data as code.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import trace as tracer

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')

def reachable_bytes(ranges):
    return {a for lo, hi in ranges for a in range(lo, hi)}

def edges(data, base, ranges):
    reached = reachable_bytes(ranges)
    out = set()
    for i in range(len(data) - 9):
        pc = base + i
        if pc not in reached or data[i] != 0x3e:       # ld a, literal bank
            continue
        bank = data[i + 1]
        write_end = None
        if data[i + 2:i + 5] == b'\xea\x00\x20':     # ld [$2000], a
            write_end = i + 5
        elif (data[i + 2:i + 7] == b'\xe0\x8e\x21\x00\x20'
              and data[i + 7] == 0x36 and data[i + 8] == bank):
            write_end = i + 9                           # mirror + ld [hl], bank
        if write_end is None:
            continue
        for j in range(write_end, min(write_end + 16, len(data) - 2)):
            if base + j not in reached:
                break
            if data[j] in (0xcd, 0xc3):                 # call / jp
                target = data[j + 1] | data[j + 2] << 8
                if 0x4000 <= target < 0x8000:
                    out.add((bank, target, pc, base + j))
                break
    return sorted(out)

if __name__ == '__main__':
    bank = int(sys.argv[1], 0)
    entries = [int(a, 0) for a in sys.argv[2:]]
    rom = open(os.path.join(ROOT, 'baserom.gb'), 'rb').read()
    base = 0 if bank == 0 else 0x4000
    data = rom[bank * 0x4000:(bank + 1) * 0x4000]
    ranges = tracer.trace(data, base, entries, stop_bank_switch=(bank != 0))
    found = edges(data, base, ranges)
    for selected, target, source, transfer in found:
        print('%02x:%04x <- %02x:%04x (transfer at $%04x)' %
              (selected, target, bank, source, transfer))
    print('%d conservative cross-bank edges' % len(found))
