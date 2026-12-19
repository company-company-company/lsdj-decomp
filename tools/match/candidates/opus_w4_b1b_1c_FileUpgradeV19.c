extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

void FileUpgradeV19(void) nonbanked {
    unsigned char *src = (unsigned char *)0xbdd0;
    unsigned char *dst = (unsigned char *)0xbdd0;
    while (dst != (unsigned char *)0xbdfa) {
        WriteSongByte(0, dst++, ReadSongByte(0, src++));
        WriteSongByte(0, dst++, ReadSongByte(0, src++));
        WriteSongByte(0, dst++, ReadSongByte(0, src++));
        ++src;
    }
}
