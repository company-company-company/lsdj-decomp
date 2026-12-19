#!/usr/bin/env python3
"""Carve every range the tracer proves is code, one at a time.

Each range goes through tools/carve.py, which reassembles and reverts itself on
any byte difference -- so a bad range stops the run instead of poisoning the
tree, and the message names the range that did it.
"""
import re, subprocess, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import trace as tracer

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
bank = int(sys.argv[1], 0)
entries = [int(a, 0) for a in sys.argv[2:]]
rom = open(os.path.join(ROOT, 'baserom.gb'), 'rb').read()
base = 0 if bank == 0 else 0x4000
data = rom[bank * 0x4000:(bank + 1) * 0x4000]

ranges = tracer.trace(data, base, entries, stop_bank_switch=(bank != 0))
path = os.path.join(ROOT, 'src', 'bank%02x.asm' % bank)
carved = [(int(a, 16), int(b, 16) + 1) for a, b in re.findall(
    r'^; ---- \$([0-9a-f]{4})\.\.\$([0-9a-f]{4}), disassembled ----$',
    open(path).read(), re.MULTILINE)]

def subtract_done(start, end):
    """Yield instruction-aligned portions not already present as assembly."""
    pending = [(start, end)]
    for lo, hi in carved:
        next_pending = []
        for a, b in pending:
            if hi <= a or lo >= b:
                next_pending.append((a, b))
            else:
                if a < lo: next_pending.append((a, lo))
                if hi < b: next_pending.append((hi, b))
        pending = next_pending
    return pending

todo = [part for s, e in ranges for part in subtract_done(s, e)]
done = bytes_done = 0
for s, e in todo:
    r = subprocess.run(['python3', 'tools/carve.py', str(bank), hex(s), hex(e)],
                       cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        print('stopped at $%04x..$%04x\n%s' % (s, e - 1, (r.stdout + r.stderr).strip()[-400:]))
        break
    done += 1; bytes_done += e - s
print('carved %d of %d new ranges, %d bytes (%d traced ranges already included)' %
      (done, len(todo), bytes_done, len(ranges)))
