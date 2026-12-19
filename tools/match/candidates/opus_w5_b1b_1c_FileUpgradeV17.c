extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

void FileUpgradeV17(void) nonbanked {
    unsigned char *p;
    unsigned char value;
    unsigned char low;
    for (p = (unsigned char *)0xbebf; p != (unsigned char *)0xbfbf; p += 0x10) {
        value = ReadSongByte(1, p);
        WriteSongByte(1, p, -(value >> 4));
        low = -(value & 0x0f);
        WriteSongByte(1, p + 1, low);
    }
}
