extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

void WriteInstrByte(unsigned char instrument, unsigned char field, unsigned char value) nonbanked {
    unsigned char *base;

    if (instrument >= 64)
        DebugTrap();
    if (field >= 16)
        DebugTrap();
    if (field == 0 && value >= 4)
        DebugTrap();
    base = (unsigned char *)0xb080 + ((unsigned int)instrument << 4);
    WriteSongByte(1, (unsigned int)(base + (unsigned int)field), value);
}
