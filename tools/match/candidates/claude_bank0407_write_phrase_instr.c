/* Bank 04: bounds-checked phrase instrument cell writer. */

extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void WritePhraseInstrument(unsigned char phrase, unsigned char row,
                           unsigned char instrument) nonbanked {
    unsigned char *address;

    if (phrase == 0xff) DebugTrap();
    if (row >= 0x10) DebugTrap();
    if (instrument > 0x40 && instrument != 0xff) DebugTrap();
    address = (unsigned char *)0xb000 + ((unsigned int)phrase << 4);
    WriteSongByte(3, (unsigned int)(address + row), instrument);
}
