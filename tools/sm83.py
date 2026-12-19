#!/usr/bin/env python3
"""An SM83 disassembler that emits rgbasm source.

⚠️ The opcode table below is hand-built and therefore wrong somewhere. That is
fine, and it is why `tools/carve.py` reassembles every region it converts and
compares the bytes before writing anything: a bad entry cannot reach the tree,
it fails in the loop that produced it. Do not trust this file; trust the check.
"""

R8      = ['b', 'c', 'd', 'e', 'h', 'l', '[hl]', 'a']
R16     = ['bc', 'de', 'hl', 'sp']
R16STK  = ['bc', 'de', 'hl', 'af']
R16MEM  = ['bc', 'de', 'hl+', 'hl-']
COND    = ['nz', 'z', 'nc', 'c']
ALU     = ['add a,', 'adc a,', 'sub a,', 'sbc a,', 'and a,', 'xor a,', 'or a,', 'cp a,']
CBOP    = ['rlc', 'rrc', 'rl', 'rr', 'sla', 'sra', 'swap', 'srl']

def _table():
    """opcode -> (format, total length in bytes). {n8} {n16} {e8} get filled in."""
    t = {}
    # block 0
    t[0x00] = ('nop', 1); t[0x10] = ('stop', 2); t[0x18] = ('jr {e8}', 2)
    t[0x08] = ('ld [{n16}], sp', 3); t[0x76] = ('halt', 1)
    for i, m in enumerate(['rlca', 'rrca', 'rla', 'rra', 'daa', 'cpl', 'scf', 'ccf']):
        t[0x07 + i * 8] = (m, 1)
    for i in range(4):
        t[0x01 + i * 16] = ('ld %s, {n16}' % R16[i], 3)
        t[0x02 + i * 16] = ('ld [%s], a' % R16MEM[i], 1)
        t[0x0A + i * 16] = ('ld a, [%s]' % R16MEM[i], 1)
        t[0x03 + i * 16] = ('inc %s' % R16[i], 1)
        t[0x0B + i * 16] = ('dec %s' % R16[i], 1)
        t[0x09 + i * 16] = ('add hl, %s' % R16[i], 1)
        t[0x20 + i * 8]  = ('jr %s, {e8}' % COND[i], 2)
    for i in range(8):
        t[0x04 + i * 8] = ('inc %s' % R8[i], 1)
        t[0x05 + i * 8] = ('dec %s' % R8[i], 1)
        t[0x06 + i * 8] = ('ld %s, {n8}' % R8[i], 2)
    # block 1: ld r8, r8 (0x76 is halt, set above)
    for d in range(8):
        for s in range(8):
            op = 0x40 + d * 8 + s
            if op != 0x76:
                t[op] = ('ld %s, %s' % (R8[d], R8[s]), 1)
    # block 2: alu a, r8
    for a in range(8):
        for s in range(8):
            t[0x80 + a * 8 + s] = ('%s %s' % (ALU[a], R8[s]), 1)
    # block 3
    for i in range(4):
        t[0xC0 + i * 8] = ('ret %s' % COND[i], 1)
        t[0xC2 + i * 8] = ('jp %s, {n16}' % COND[i], 3)
        t[0xC4 + i * 8] = ('call %s, {n16}' % COND[i], 3)
        t[0xC1 + i * 16] = ('pop %s' % R16STK[i], 1)
        t[0xC5 + i * 16] = ('push %s' % R16STK[i], 1)
    for a in range(8):
        t[0xC6 + a * 8] = ('%s {n8}' % ALU[a], 2)
        t[0xC7 + a * 8] = ('rst $%02x' % (a * 8), 1)
    t[0xC3] = ('jp {n16}', 3);  t[0xC9] = ('ret', 1);   t[0xCD] = ('call {n16}', 3)
    t[0xD9] = ('reti', 1)
    t[0xE0] = ('ldh [{a8}], a', 2); t[0xF0] = ('ldh a, [{a8}]', 2)
    t[0xE2] = ('ldh [c], a', 1);    t[0xF2] = ('ldh a, [c]', 1)
    t[0xEA] = ('ld [{n16}], a', 3); t[0xFA] = ('ld a, [{n16}]', 3)
    t[0xE8] = ('add sp, {e8}', 2);  t[0xF8] = ('ld hl, sp{e8s}', 2)
    t[0xE9] = ('jp hl', 1);         t[0xF9] = ('ld sp, hl', 1)
    t[0xF3] = ('di', 1);            t[0xFB] = ('ei', 1)
    return t

OPS = _table()

def decode(data, i, addr):
    """-> (text, length) or (None, 1) for an opcode with no encoding."""
    op = data[i]
    if op == 0xCB:
        if i + 1 >= len(data):
            return None, 1
        cb = data[i + 1]
        hi, lo = cb >> 3, cb & 7
        if cb < 0x40:
            return '%s %s' % (CBOP[hi], R8[lo]), 2
        return '%s %d, %s' % (['bit', 'res', 'set'][(cb >> 6) - 1], hi & 7, R8[lo]), 2
    if op not in OPS:
        return None, 1                        # undefined opcode: keep it as data
    # ⚠️ STOP IS $10 PLUS AN OPERAND BYTE, and rgbasm always writes that byte as
    # $00. Anything else cannot round-trip, so it is not a `stop` we can emit --
    # and in practice a $10 followed by something else is data being read as
    # code. Found by the byte check, in the middle of a descending table.
    if op == 0x10 and (i + 1 >= len(data) or data[i + 1] != 0):
        return None, 1
    fmt, ln = OPS[op]
    if i + ln > len(data):
        return None, 1
    if '{n16}' in fmt:
        fmt = fmt.replace('{n16}', '$%04x' % (data[i + 1] | (data[i + 2] << 8)))
    if '{a8}' in fmt:
        fmt = fmt.replace('{a8}', '$ff%02x' % data[i + 1])
    if '{n8}' in fmt:
        fmt = fmt.replace('{n8}', '$%02x' % data[i + 1])
    if '{e8s}' in fmt:                        # ld hl, sp+n -- signed, sign written
        v = data[i + 1] - 256 if data[i + 1] > 127 else data[i + 1]
        fmt = fmt.replace('{e8s}', '%+d' % v)
    if '{e8}' in fmt:
        v = data[i + 1] - 256 if data[i + 1] > 127 else data[i + 1]
        if fmt.startswith('add sp'):
            fmt = fmt.replace('{e8}', '%d' % v)
        else:                                  # jr: an absolute target reads better
            fmt = fmt.replace('{e8}', '$%04x' % ((addr + 2 + v) & 0xFFFF))
    return fmt, ln

def disassemble(data, start, end, base):
    """Rows of (addr, nbytes, text). `base` is the address `data[0]` sits at."""
    out, i = [], start
    while i < end:
        text, ln = decode(data, i, base + i)
        if text is None:
            out.append((base + i, 1, 'db $%02x' % data[i]))
            i += 1
        else:
            out.append((base + i, ln, text))
            i += ln
    return out
