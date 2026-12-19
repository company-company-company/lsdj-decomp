extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char PhraseReadCmdVal(unsigned char phrase,
                               unsigned char row) nonbanked {
    unsigned int address;

    if (phrase == 0xff) DebugTrap();
    if (row >= 0x10) DebugTrap();
    /* The ROM initializes the pre-decrement loop to five: four shifts. */
    address = (unsigned int)0xb000 + ((unsigned int)phrase << 4) + row;
    return ReadSongByte(3, address);
}
