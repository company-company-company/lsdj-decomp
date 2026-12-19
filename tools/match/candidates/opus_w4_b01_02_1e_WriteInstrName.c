extern unsigned char wNameEditBuf[];
extern void DebugTrap(void) nonbanked;
extern unsigned int MulU16(unsigned int a, unsigned int b) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

void WriteInstrName(unsigned char instrument) nonbanked {
    unsigned int address;
    if (instrument >= 64)
        DebugTrap();
    address = (unsigned int)0xbe7a + MulU16(instrument, 5);
    WriteSongByte(0, (unsigned char *)address++, wNameEditBuf[0]);
    WriteSongByte(0, (unsigned char *)address++, wNameEditBuf[1]);
    WriteSongByte(0, (unsigned char *)address++, wNameEditBuf[2]);
    WriteSongByte(0, (unsigned char *)address++, wNameEditBuf[3]);
    WriteSongByte(0, (unsigned char *)address++, wNameEditBuf[4]);
}
