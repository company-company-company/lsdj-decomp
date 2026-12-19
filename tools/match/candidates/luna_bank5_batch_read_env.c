extern unsigned char Table;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char TableReadEnv(unsigned char row) nonbanked {
    unsigned char *base;

    if (row >= 0x10) DebugTrap();
    if (Table >= 0x20) DebugTrap();
    base = (unsigned char *)0xb690 + ((unsigned int)Table << 4);
    return ReadSongByte(0, (unsigned int)(base + row));
}
