extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked {
    unsigned char *base;
    if (chain & 0x80)
        DebugTrap();
    if (row >= 16)
        DebugTrap();
    base = (unsigned char *)0xa080 + ((unsigned int)chain << 4);
    return ReadSongByte(1, (unsigned int)(base + row));
}
