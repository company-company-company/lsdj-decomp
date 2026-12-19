extern unsigned char Table;
extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void GetTableTranspose(unsigned char row, unsigned char value) nonbanked {
    unsigned char *base;

    if (row >= 0x10) DebugTrap();
    if (Table >= 0x20) DebugTrap();
    base = (unsigned char *)0xb480 + ((unsigned int)Table << 4);
    WriteSongByte(1, (unsigned int)(base + row), value);
}
