/* Bank 1C small upgrade helpers. */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern const unsigned char RemapBitsTable[8];

/* $6585: read the 4-byte record idx at $B293; values >= $80 read as $FF. */
unsigned char FileUpgradeReadByte(unsigned char idx) nonbanked {
    unsigned char value = ReadSongByte(0, (unsigned char *)0xb293 + ((unsigned int)idx << 2));
    unsigned char result;
    if (value & 0x80)
        result = 0xff;
    else
        result = value;
    return result;
}

/* NEAR MISS, not in manifest: 2 extra bytes (ld c,a / ld a,c around int widen). */
/* $68C5: remap the low three bits through RemapBitsTable, keep the high nibble. */
unsigned char FileUpgradeRemapBits(unsigned char value) nonbanked {
    unsigned int low = RemapBitsTable[value & 0x07];
    return (value & 0xf0) | low;
}

/* NEAR MISS, not in manifest: ROM reuses A for both stores. */
/* $6973: increment the low nibble of *p unless its high nibble is $8. */
void FileCheckByte6973(unsigned char *p) nonbanked {
    unsigned char value = *p;
    unsigned char high = value & 0xf0;
    if (high == 0x80)
        return;
    *p = high;
    value++;
    value &= 0x0f;
    high |= value;
    *p = high;
}
