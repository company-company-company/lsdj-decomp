/* Bank 04: bounds-checked phrase note / instrument cell writers. */

extern unsigned char wPhrase;
extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void WritePhraseNote(unsigned char row, unsigned char value) nonbanked {
    unsigned char *address;

    address = (unsigned char *)(row + (unsigned int)0xa000);
    if (row >= 0x10) DebugTrap();
    if (wPhrase == 0xff) DebugTrap();
    address += (unsigned int)wPhrase << 4;
    WriteSongByte(0, (unsigned int)address, value);
}
