extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char PhraseReadNoteSram(unsigned char phrase,
                                 unsigned char row) nonbanked {
    unsigned char *address;
    unsigned char value;
    unsigned char valid;

    address = (unsigned char *)(row + (unsigned int)0xa000);
    if (phrase == 0xff) DebugTrap();
    if (row >= 0x10) DebugTrap();
    address += (unsigned int)phrase << 4;
    value = ReadSongByte(2, (unsigned int)address);
    valid = value > 0x13;
    valid = !valid;
    if (!valid) value = 0;
    return value;
}
