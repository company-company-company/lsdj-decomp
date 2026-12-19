extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void WriteWorkRow(unsigned char phrase, unsigned char row,
                  unsigned char value) nonbanked {
    unsigned char *address;

    address = (unsigned char *)(row + (unsigned int)0xaff0);
    if (phrase == 0xff) DebugTrap();
    if (row >= 0x10) DebugTrap();
    address += (unsigned int)phrase << 4;
    WriteSongByte(2, (unsigned int)address, value);
}
