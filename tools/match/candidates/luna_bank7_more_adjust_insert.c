extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteBookmarkByte(unsigned int address, unsigned char value) nonbanked;

void AdjustBookmarksOnInsert(unsigned char first, unsigned char last) nonbanked {
    unsigned char slot = 15;
    unsigned char value;
    unsigned char *address;
    do {
        address = (unsigned char *)0xaff0 + slot;
        value = ReadSongByte(0, (unsigned int)address);
        if (value != 0xff && value >= first) {
            value -= first;
            value += last;
            if (first < value) WriteBookmarkByte((unsigned int)address, value);
            else WriteBookmarkByte((unsigned int)address, 0xff);
        }
    } while (slot--);
}
