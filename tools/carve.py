#!/usr/bin/env python3
"""Turn a range of raw bytes in a bank into disassembled code.

    python3 tools/carve.py <bank> <start> <end>      addresses in CPU space

Splices the disassembly into src/bankNN.asm, reassembles, and compares against
the ROM. **If a single byte moved it puts the file back**, so a wrong opcode
table entry or a range that starts mid-instruction cannot land in the tree -- it
fails here, in the tool that made it.
"""
import os, re, subprocess, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import sm83

bank  = int(sys.argv[1], 0)
start = int(sys.argv[2], 0)
end   = int(sys.argv[3], 0)
base  = 0x0000 if bank == 0 else 0x4000
path  = os.path.join(ROOT, 'src', 'bank%02x.asm' % bank)

rom  = open(os.path.join(ROOT, 'baserom.gb'), 'rb').read()
data = rom[bank * 0x4000:(bank + 1) * 0x4000]
if not (base <= start < end <= base + 0x4000):
    sys.exit('range is outside bank %02x' % bank)

src   = open(path).read()
lines = src.split('\n')

# ⚠️ A LINE NUMBER IS NOT AN ADDRESS once anything has been carved. The first
# version worked out where to splice by assuming every line was sixteen bytes,
# which is true of a freshly generated bank and false the moment one region has
# been converted -- the second carve then replaced a DIFFERENT range that also
# happened to be db lines, so the guard passed and the bytes duplicated. The
# link caught it; nothing else would have.
#
# So walk the file and account for every byte: a db line is as many bytes as it
# has values, and a carved block covers exactly the range its header states.
CARVED = re.compile(r'^; ---- \$([0-9a-f]{4})\.\.\$([0-9a-f]{4}), disassembled ----$')
spans, addr, i = [], base, 0
while i < len(lines):
    m = CARVED.match(lines[i])
    if m:
        lo, hi = int(m.group(1), 16), int(m.group(2), 16)
        j = i + 1
        while j < len(lines) and lines[j].startswith('    ') and not lines[j].startswith('    db '):
            j += 1
        spans.append((i, j - 1, lo, hi + 1, 'code'))
        addr = hi + 1
        i = j
        continue
    if lines[i].startswith('    db '):
        n = len(lines[i][7:].split(','))
        spans.append((i, i, addr, addr + n, 'db'))
        addr += n
    i += 1

hit = [s2 for s2 in spans if s2[2] < end and s2[3] > start]
if not hit:
    sys.exit('no bytes at $%04x..$%04x in bank %02x' % (start, end - 1, bank))
if any(s2[4] != 'db' for s2 in hit):
    sys.exit('that range has already been worked on by hand; carve is for raw bytes only')

s_line, e_line = hit[0][0], hit[-1][1]
region_start, region_end = hit[0][2], hit[-1][3]
head_bytes = start - region_start

rows = sm83.disassemble(data, start - base, end - base, base)
real_end = start + sum(ln for _, ln, _ in rows)
# the last instruction can overshoot `end`; pull in whatever db lines it reached into
while real_end > region_end:
    nxt = [s2 for s2 in spans if s2[2] == region_end]
    if not nxt or nxt[0][4] != 'db':
        sys.exit('the last instruction runs into code that is already carved')
    e_line, region_end = nxt[0][1], nxt[0][3]

out = []
if head_bytes:
    o = region_start - base
    out.append('    db ' + ','.join('$%02x' % c for c in data[o:o + head_bytes]))
out.append('')
out.append('; ---- $%04x..$%04x, disassembled ----' % (start, real_end - 1))
for addr2, ln, text in rows:
    out.append('    %s' % text)
out.append('')
if region_end > real_end:
    out.append('    db ' + ','.join('$%02x' % c for c in data[real_end - base:region_end - base]))

backup = src
lines[s_line:e_line + 1] = out
open(path, 'w').write('\n'.join(lines))

r = subprocess.run(['make', 'compare'], cwd=ROOT, capture_output=True, text=True)
if 'OK' in r.stdout:
    print('carved $%04x..$%04x in bank %02x -- still byte-identical' % (start, end - 1, bank))
else:
    open(path, 'w').write(backup)
    print('REVERTED: the build stopped matching\n' + (r.stdout + r.stderr).strip()[-600:])
    sys.exit(1)
