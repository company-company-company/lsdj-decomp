extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

unsigned char ReadSeqByte(unsigned char channel, unsigned char row) nonbanked {
    unsigned char *base;
    unsigned char chain;

    if (channel >= 4)
        DebugTrap();
    if (row >= 192)
        DebugTrap();
    base = (unsigned char *)0xb290 + ((unsigned int)row << 2);
    chain = ReadSongByte(0, (unsigned int)(base + channel));
    return chain & 0x80 ? 0xff : chain;
}
