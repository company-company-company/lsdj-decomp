extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void ShowMax16Marks(void) nonbanked;
extern void WriteBookmarkByte(unsigned int address, unsigned char value) nonbanked;
extern void SortBookmarks(void) nonbanked;

void AddBookmark(unsigned char row) nonbanked {
    if (ReadSongByte(0, 0xafff) != 0xff) {
        FarCall(1, (unsigned int)ShowMax16Marks);
        return;
    }
    WriteBookmarkByte(0xafff, row);
    SortBookmarks();
}
