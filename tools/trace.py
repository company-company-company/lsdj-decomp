#!/usr/bin/env python3
"""Follow control flow from an entry point and report which bytes are CODE.

Straight-line disassembly cannot tell code from data: it decodes a table of
bytes into plausible instructions, and `make compare` does not object because
re-encoding them gives the same bytes back. That is the one error the byte check
CANNOT catch, so it needs a different instrument.

This is that instrument -- recursive descent. A byte is code only if control
flow reaches it from somewhere known to execute.
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sm83

def trace(data, base, entries, limit=None, stop_bank_switch=False,
          external_edges=None):
    """-> sorted list of (start, end) ranges reachable as code."""
    lo, hi = base, base + len(data)
    seen, todo = set(), list(entries)
    while todo:
        pc = todo.pop()
        while True:
            if not (lo <= pc < hi) or pc in seen:
                break
            i = pc - base
            text, ln = sm83.decode(data, i, pc)
            if text is None:
                break                                  # undefined: not code
            for k in range(ln):
                seen.add(pc + k)
            op = data[i]
            nxt = pc + ln

            # In ROMX a call after an MBC write belongs to the NEW bank, not
            # necessarily the bank whose bytes `data` contains. Following it
            # locally is the most dangerous possible false positive: the
            # resulting instructions can re-encode perfectly while naming
            # data as code. Stop this path at a bank write; trace_rom.py owns
            # the cross-bank edge once the selected bank is proven.
            direct_bank_write = op == 0xEA and i + 2 < len(data) and data[i + 1:i + 3] == b'\x00\x20'
            hl_bank_write = (op == 0x36 or 0x70 <= op <= 0x77) and i >= 3 and data[i - 3:i] == b'\x21\x00\x20'
            if stop_bank_switch and (direct_bank_write or hl_bank_write):
                break

            def target16():
                return data[i + 1] | (data[i + 2] << 8)
            def target8():
                v = data[i + 1] - 256 if data[i + 1] > 127 else data[i + 1]
                return (pc + 2 + v) & 0xFFFF
            def queue(target):
                if lo <= target < hi:
                    todo.append(target)
                elif external_edges is not None:
                    external_edges.append((pc, target))

            if op == 0x18:                             # jr
                pc = target8(); continue
            if op in (0x20, 0x28, 0x30, 0x38):         # jr cc
                todo.append(target8()); pc = nxt; continue
            if op == 0xC3:                             # jp
                target = target16()
                if not lo <= target < hi:
                    if external_edges is not None:
                        external_edges.append((pc, target))
                    break
                pc = target; continue
            if op in (0xC2, 0xCA, 0xD2, 0xDA):         # jp cc
                queue(target16()); pc = nxt; continue
            if op == 0xCD:                             # call
                queue(target16()); pc = nxt; continue
            if op in (0xC4, 0xCC, 0xD4, 0xDC):         # call cc
                queue(target16()); pc = nxt; continue
            if op == 0xE9:                             # jp hl
                # SDCC emits computed dispatches as `jp hl` followed by a
                # contiguous table of three-byte absolute jumps. The table is
                # data, but each encoded destination is a proven executable
                # edge. Do not mark the table itself as code.
                table = i + 1
                jump_entries = 0
                while table + 2 < len(data) and data[table] == 0xC3:
                    target = data[table + 1] | data[table + 2] << 8
                    if lo <= target < hi:
                        todo.append(target)
                        jump_entries += 1
                    table += 3
                # A second measured SDCC form stores little-endian function
                # pointers directly after `jp hl`, with zero denoting an empty
                # case. Require at least two consecutive valid entries so an
                # arbitrary code tail cannot create an edge by coincidence.
                if not jump_entries:
                    pointers = []
                    table = i + 1
                    while table + 1 < len(data):
                        target = data[table] | data[table + 1] << 8
                        if target != 0 and not lo <= target < hi:
                            break
                        pointers.append(target)
                        table += 2
                    if len(pointers) >= 2:
                        todo.extend(target for target in pointers if target)
                break
            if op in (0xC9, 0xD9, 0x76, 0x10):         # ret reti halt stop
                break
            if op in (0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xEF, 0xF7, 0xFF):   # rst
                todo.append(op & 0x38); pc = nxt; continue
            pc = nxt

    out, run = [], None
    for a in sorted(seen):
        if run and a == run[1]:
            run = (run[0], a + 1)
        else:
            if run: out.append(run)
            run = (a, a + 1)
    if run: out.append(run)
    return out

if __name__ == '__main__':
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
    bank = int(sys.argv[1], 0)
    entries = [int(a, 0) for a in sys.argv[2:]]
    rom = open(os.path.join(root, 'baserom.gb'), 'rb').read()
    base = 0 if bank == 0 else 0x4000
    data = rom[bank * 0x4000:(bank + 1) * 0x4000]
    rs = trace(data, base, entries, stop_bank_switch=(bank != 0))
    total = sum(e - s for s, e in rs)
    print('%d ranges, %d bytes of %d reachable (%.1f%%)' % (
        len(rs), total, len(data), 100.0 * total / len(data)))
    for s, e in rs[:40]:
        print('  $%04x..$%04x  (%d)' % (s, e - 1, e - s))
    if len(rs) > 40:
        print('  ... %d more' % (len(rs) - 40))
