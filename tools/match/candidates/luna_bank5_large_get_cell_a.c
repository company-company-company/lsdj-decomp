extern unsigned char Table;
extern unsigned int TableCellAPtr;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char TableGetCellA(unsigned char row) nonbanked {
    unsigned char *base = (unsigned char *)TableCellAPtr;
    unsigned char value;

    if (row >= 0x10) DebugTrap();
    if (Table >= 0x20) DebugTrap();
    base += (unsigned int)Table << 4;
    value = ReadSongByte(1, (unsigned int)(base + row));
    return value <= 0x13 ? value : 0;
}
