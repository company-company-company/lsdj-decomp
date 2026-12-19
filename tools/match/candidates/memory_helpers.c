extern unsigned char Bookmarks[];
extern void MemSet(void *destination, unsigned char value,
                   unsigned int count) nonbanked;

void ClearBookmarks(void) nonbanked {
    MemSet(Bookmarks, 0xff, 16);
}
