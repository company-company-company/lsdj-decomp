extern unsigned char wNameEditBuf[];
extern const unsigned char TxtEmptyName[];
extern void DebugTrap(void) nonbanked;
extern void strcpy(unsigned char *dest, const unsigned char *src) nonbanked;
extern unsigned int MulU16(unsigned int a, unsigned int b) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, const unsigned char *address) nonbanked;

void CopyInstrName(unsigned char instrument) nonbanked {
    unsigned int address;
    if (instrument > 64)
        DebugTrap();
    if (instrument == 64) {
        strcpy(wNameEditBuf, TxtEmptyName);
        return;
    }
    address = (unsigned int)0xbe7a + MulU16(instrument, 5);
    wNameEditBuf[0] = ReadSongByte(0, (const unsigned char *)address++);
    wNameEditBuf[1] = ReadSongByte(0, (const unsigned char *)address++);
    wNameEditBuf[2] = ReadSongByte(0, (const unsigned char *)address++);
    wNameEditBuf[3] = ReadSongByte(0, (const unsigned char *)address++);
    wNameEditBuf[4] = ReadSongByte(0, (const unsigned char *)address);
    wNameEditBuf[5] = 0;
}
