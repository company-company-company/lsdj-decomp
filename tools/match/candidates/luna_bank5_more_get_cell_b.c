extern unsigned char Table;
extern unsigned int TableCellBPtr;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char TableGetCellB(unsigned char row) nonbanked {
    unsigned char *base = (unsigned char *)TableCellBPtr;

    if (row >= 0x10) DebugTrap();
    if (Table >= 0x20) DebugTrap();
    base += (unsigned int)Table << 4;
    return ReadSongByte(1, (unsigned int)(base + row));
}
