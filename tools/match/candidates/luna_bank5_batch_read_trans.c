extern unsigned char Table;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char TableReadTrans(unsigned char row) nonbanked {
    unsigned char *base;

    if (row >= 0x10) DebugTrap();
    if (Table >= 0x20) DebugTrap();
    base = (unsigned char *)0xb480 + ((unsigned int)Table << 4);
    return ReadSongByte(1, (unsigned int)(base + row));
}
