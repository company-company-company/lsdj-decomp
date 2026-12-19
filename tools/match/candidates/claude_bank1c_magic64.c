/* Bank 1C $4057: 1 if any 'rb' format marker in SRAM banks 4/5/7 is missing. */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;

unsigned char CheckFileMagic64(void) nonbanked {
    if (ReadSongByte(4, (unsigned char *)0xbe78) != 'r')
        return 1;
    if (ReadSongByte(4, (unsigned char *)0xbe79) != 'b')
        return 1;
    if (ReadSongByte(5, (unsigned char *)0xbe80) != 'r')
        return 1;
    if (ReadSongByte(5, (unsigned char *)0xbe81) != 'b')
        return 1;
    if (ReadSongByte(7, (unsigned char *)0xbff0) != 'r')
        return 1;
    if (ReadSongByte(7, (unsigned char *)0xbff1) != 'b')
        return 1;
    return 0;
}
