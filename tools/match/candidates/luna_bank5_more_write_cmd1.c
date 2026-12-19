extern unsigned char Table;
extern unsigned int TableCellAPtr;
extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void WriteTableCmd1(unsigned char row, unsigned char command) nonbanked {
    unsigned char *base = (unsigned char *)TableCellAPtr;

    if (row >= 0x10) DebugTrap();
    if (Table >= 0x20) DebugTrap();
    if (command > 0x13) DebugTrap();
    base += (unsigned int)Table << 4;
    WriteSongByte(1, (unsigned int)(base + row), command);
}
