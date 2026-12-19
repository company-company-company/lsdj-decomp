extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;

void FileUpgradeV2(void) nonbanked {
    unsigned char *p;
    unsigned char value, lo;
    for (p = (unsigned char *)0xb690; p != (unsigned char *)0xb890; p++) {
        value = ReadSongByte(0, p);
        lo = value & 0x0f;
        if (lo && lo != 0x0f)
            WriteSongByte(0, p, value + 1);
    }
}
