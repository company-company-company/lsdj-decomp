/* Bank 1C song-format upgrade callbacks and loops. */
extern unsigned char FileReadInstrByte(unsigned char field) nonbanked;
extern void FileWriteInstrByte(unsigned char field, unsigned char value) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

/* NEAR MISS, not in manifest: stack-slot/int-temp layout differs. */
/* $6134: v0 kit instruments: move bit 5 of fields 2/9 into field 5, +8. */
void FileUpgradeV0Kit(void) nonbanked {
    unsigned char f2, f5, f9, t2, t9;
    f2 = FileReadInstrByte(2);
    f5 = FileReadInstrByte(5);
    f9 = FileReadInstrByte(9);
    t2 = f2 & 0x20;
    t9 = f9 & 0x20;
    f2 &= ~0x20;
    f9 &= ~0x20;
    f2 += 8;
    f9 += 8;
    FileWriteInstrByte(2, f2);
    FileWriteInstrByte(9, f9);
    if (t2)
        f5 |= 0x40;
    if (t9)
        f5 |= 0x20;
    FileWriteInstrByte(5, f5);
}

/* $61E6: v1 kit instruments: fields 2 and 9 lose 8. */
void FileUpgradeV1Kit(void) nonbanked {
    unsigned char f2, f9;
    f2 = FileReadInstrByte(2);
    f9 = FileReadInstrByte(9);
    f2 -= 8;
    f9 -= 8;
    FileWriteInstrByte(2, f2);
    FileWriteInstrByte(9, f9);
}

/* NEAR MISS, not in manifest: ROM forwards E after the local store (no matching peephole). */
/* $622D: bump song bytes $B690-$B88F whose low nibble is not 0 or $F. */
void FileUpgradeV2(void) nonbanked {
    unsigned char *p;
    unsigned char value, lo;
    for (p = (unsigned char *)0xb690; p != (unsigned char *)0xb890; p++) {
        value = ReadSongByte(0, p);
        lo = value & 0x0f;
        if (lo != 0 && lo != 0x0f)
            WriteSongByte(0, p, value + 1);
    }
}

/* NEAR MISS, not in manifest: needs ld b,a/ld a,b removal before or. */
/* $628B: v3 pulse/wave instruments: remap field 5 bits 1-2. */
void FileUpgradeV3Pulse(void) nonbanked {
    unsigned char value = FileReadInstrByte(5);
    switch (value & 0x06) {
    case 0x02:
        value |= 0x10;
        break;
    case 0x04:
        value = (value & 0xf9) | 0x10;
        break;
    case 0x06:
        value = (value & 0xf9) | 0x14;
        break;
    }
    FileWriteInstrByte(5, value);
}

/* NEAR MISS, not in manifest: needs ld b,a/ld a,b removal before or. */
/* $62D3: v3 kit instruments: remap field 5 bits 1-2. */
void FileUpgradeV3Kit(void) nonbanked {
    unsigned char value = FileReadInstrByte(5);
    switch (value & 0x06) {
    case 0x02:
        value |= 0x10;
        break;
    case 0x04:
        value |= 0x80;
        break;
    }
    value = (value & 0xf9) | 0x01;
    FileWriteInstrByte(5, value);
}

/* NEAR MISS, not in manifest: ROM drops a dead local store and forwards E. */
/* $6336: song bytes $BEB4.. stride $10: duplicate low nibble into high. */
void FileUpgradeV4(void) nonbanked {
    unsigned char *p;
    unsigned char value, v;
    for (p = (unsigned char *)0xbeb4; p != (unsigned char *)0xbfb4; p += 0x10) {
        v = ReadSongByte(1, p);
        value = v | (v << 4);
        WriteSongByte(1, p, value);
    }
}

/* $6395: v5 wave instruments: split field $E nibbles into fields $A/$B. */
void FileUpgradeV5Wave(void) nonbanked {
    unsigned char value = FileReadInstrByte(0x0e);
    FileWriteInstrByte(0x0a, value >> 4);
    FileWriteInstrByte(0x0b, value & 0x0f);
}

/* $63D6: v6 wave instruments: invert field $A, field $B -= 3. */
void FileUpgradeV6Wave(void) nonbanked {
    unsigned char value, inverted;
    value = FileReadInstrByte(0x0a);
    inverted = 0x0f - value;
    FileWriteInstrByte(0x0a, inverted);
    value = FileReadInstrByte(0x0b);
    value -= 3;
    FileWriteInstrByte(0x0b, value);
}

/* $64E7: v8 wave instruments: invert field 2 low nibble. */
void FileUpgradeV8Wave(void) nonbanked {
    unsigned char value = FileReadInstrByte(2);
    value = 0x0f ^ value;
    FileWriteInstrByte(2, value);
}

/* $6513: v9 wave instruments: field 9 cycles 0-3. */
void FileUpgradeV9Wave(void) nonbanked {
    unsigned char value = FileReadInstrByte(9);
    value++;
    value &= 0x03;
    FileWriteInstrByte(9, value);
}

/* $6540: v10 pulse/noise instruments: field 9 from field 1 low nibble. */
void FileUpgradeV10Pulse(void) nonbanked {
    unsigned char value = FileReadInstrByte(1);
    value &= 0x0f;
    if (value > 8)
        value = 0xf0;
    else
        value = 0;
    FileWriteInstrByte(9, value);
}

extern unsigned char FileUpgradeClampNibble(unsigned char value) nonbanked;
extern unsigned char FileUpgradeRemapBits(unsigned char value) nonbanked;

/* $68F9: v12 pulse/noise instruments: remap fields 1, 9 and $A. */
void FileUpgradeV12Pulse(void) nonbanked {
    unsigned char value;
    value = FileReadInstrByte(1);
    value = FileUpgradeRemapBits(value);
    FileWriteInstrByte(1, value);
    value = FileReadInstrByte(9);
    value = FileUpgradeRemapBits(value);
    FileWriteInstrByte(9, value);
    value = FileReadInstrByte(0x0a);
    value = FileUpgradeRemapBits(value);
    FileWriteInstrByte(0x0a, value);
}

/* $6A72: v14 pulse/noise instruments: clamp fields 1, 9 and $A. */
void FileUpgradeV14Pulse(void) nonbanked {
    unsigned char value;
    value = FileReadInstrByte(1);
    value = FileUpgradeClampNibble(value);
    FileWriteInstrByte(1, value);
    value = FileReadInstrByte(9);
    value = FileUpgradeClampNibble(value);
    FileWriteInstrByte(9, value);
    value = FileReadInstrByte(0x0a);
    value = FileUpgradeClampNibble(value);
    FileWriteInstrByte(0x0a, value);
}

/* $6AEC: v15 wave instruments: field 3 = field 2 high nibble. */
void FileUpgradeV15Wave(void) nonbanked {
    unsigned char value = FileReadInstrByte(2);
    value &= 0xf0;
    FileWriteInstrByte(3, value);
}

/* NEAR MISS, not in manifest: needs both lsdj.peep and clone_synth.peep rules. */
/* $6C29: v17 pulse instruments: field $B from field 7. */
void FileUpgradeV17bPulse(void) nonbanked {
    unsigned char value = FileReadInstrByte(7);
    value = (value << 1) & 0x78;
    FileWriteInstrByte(0x0b, value);
}
