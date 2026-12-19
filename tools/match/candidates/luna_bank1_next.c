/* Bank 1 $4D67-$4DD2: mark one phrase-allocation bit. */
extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void UiValidateByte(unsigned char value) nonbanked {
    unsigned char *address;

    if (value >= 0x80)
        DebugTrap();

    address = (unsigned char *)0xbea2 + (value >> 3);
    value &= 7;
    WriteSongByte(1, (unsigned int)address, ReadSongByte(1, (unsigned int)address) | (1u << value));
}
