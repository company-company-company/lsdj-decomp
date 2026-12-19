/* Despite its inherited name, this routine writes the selected table's row. */
extern unsigned char Table;
extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void GetTableEnvelope(unsigned char row, unsigned char value) nonbanked {
    unsigned char *address;

    if (row >= 0x10) DebugTrap();
    if (Table >= 0x20) DebugTrap();
    address = (unsigned char *)0xb690 + ((unsigned int)Table << 4) + row;
    WriteSongByte(0, (unsigned int)address, value);
}
