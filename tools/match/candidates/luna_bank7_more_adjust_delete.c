extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteBookmarkByte(unsigned int address, unsigned char value) nonbanked;
extern void SortBookmarks(void) nonbanked;

void AdjustBookmarksOnDelete(unsigned char first, unsigned char last) nonbanked {
    unsigned char slot = 15;
    unsigned char value;
    unsigned char *address;
    do {
        address = (unsigned char *)0xaff0 + slot;
        value = ReadSongByte(0, (unsigned int)address);
        if (value != 0xff && value >= first) {
            if (value < last) {
                WriteBookmarkByte((unsigned int)address, 0xff);
            } else {
                value -= last;
                value += first;
                WriteBookmarkByte((unsigned int)address, value);
            }
        }
    } while (slot--);
    SortBookmarks();
}
