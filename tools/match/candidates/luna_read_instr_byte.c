/* Bank 0 $0A91-$0AE1: read one byte from instrument SRAM. */
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

unsigned char ReadInstrByte(unsigned char instrument, unsigned char field) nonbanked {
    unsigned char *address;
    unsigned int offset;

    if (instrument >= 0x40)
        DebugTrap();
    if (field >= 0x10)
        DebugTrap();

    offset = (unsigned int)instrument;
    offset <<= 4;
    address = (unsigned char *)0xb080 + offset;
    return ReadSongByte(1, address + field);
}
