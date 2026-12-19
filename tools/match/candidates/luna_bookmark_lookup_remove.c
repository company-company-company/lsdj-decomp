extern unsigned char IsBookmarked(unsigned char row) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteBookmarkByte(unsigned char *address, unsigned char value) nonbanked;
extern void SortBookmarks(void) nonbanked;

void RemoveBookmark(unsigned char row) nonbanked {
    volatile unsigned char slot;
    unsigned char *address;
    if (!IsBookmarked(row)) return;
    slot = 0;
    while (slot < 16) {
        address = (unsigned char *)0xaff0 + slot;
        if (row == ReadSongByte(0, address))
            WriteBookmarkByte(address, 0xff);
        slot++;
    }
    SortBookmarks();
}
