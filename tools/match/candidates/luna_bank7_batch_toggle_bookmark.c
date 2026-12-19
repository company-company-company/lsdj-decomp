extern unsigned char IsBookmarked(unsigned char row) nonbanked;
extern void AddBookmark(unsigned char row) nonbanked;
extern void RemoveBookmark(unsigned char row) nonbanked;

void ToggleBookmark(unsigned char row) nonbanked {
    if (IsBookmarked(row)) {
        RemoveBookmark(row);
    } else {
        AddBookmark(row);
    }
}
