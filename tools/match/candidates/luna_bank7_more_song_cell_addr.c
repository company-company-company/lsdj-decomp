extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

void SongCellAddr(unsigned char col, unsigned char row, unsigned char value) nonbanked {
    unsigned char *address;
    if (col >= 4) DebugTrap();
    if (row > 0xbf) DebugTrap();
    if (value != 0xff && value >= 0x80) DebugTrap();
    address = (unsigned char *)0xb290 + ((unsigned int)row << 2);
    WriteSongByte(0, (unsigned int)(address + col), value);
}
