/* Scan all 16 slots so duplicate bookmarks are removed before sorting. */
extern unsigned char IsBookmarked(unsigned char row) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteBookmarkByte(unsigned char *address, unsigned char value) nonbanked;
extern void SortBookmarks(void) nonbanked;

void RemoveBookmark(unsigned char row) nonbanked {
    unsigned char slot;
    unsigned char *address;

    /* Taking the address keeps the loop counter on the stack in SDCC 2.2.1. */
    &slot;
    if (!IsBookmarked(row)) return;
    for (slot = 0; slot < 16; ++slot) {
        address = (unsigned char *)0xaff0 + slot;
        if (row == ReadSongByte(0, address))
            WriteBookmarkByte(address, 0xff);
    }
    SortBookmarks();
}
