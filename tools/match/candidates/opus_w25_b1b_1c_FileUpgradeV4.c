extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

void FileUpgradeV4(void) nonbanked {
    unsigned char *p;
    for (p = (unsigned char *)0xbeb4; p != (unsigned char *)0xbfb4; p += 0x10) {
        unsigned char value = ReadSongByte(1, p);
        value = value | (value << 4);
        WriteSongByte(1, p, value);
    }
}
