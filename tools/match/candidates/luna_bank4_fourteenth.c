extern unsigned char wPhrase;
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                  unsigned int address) nonbanked;

unsigned char PhraseStepPtr(unsigned char row) nonbanked {
    unsigned char *address;

    address = (unsigned char *)(row + (unsigned int)0xa000);
    if (row >= 0x10) DebugTrap();
    if (wPhrase == 0xff) DebugTrap();
    address += (unsigned int)wPhrase << 4;
    return ReadSongByte(0, (unsigned int)address);
}
