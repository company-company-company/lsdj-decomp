extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char PhraseReadCmdSram(unsigned char phrase,
                                unsigned char row) nonbanked {
    unsigned char *address;

    address = (unsigned char *)(row + (unsigned int)0xaff0);
    if (phrase == 0xff) DebugTrap();
    if (row >= 0x10) DebugTrap();
    address += (unsigned int)phrase << 4;
    return ReadSongByte(2, (unsigned int)address);
}
