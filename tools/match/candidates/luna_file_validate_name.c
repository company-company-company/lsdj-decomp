/* Bank 1C $5597-$55F0: constrain the file cursor to available rows. */
extern unsigned char wFileCursor;
extern unsigned char wFileScroll;
extern unsigned char FileFindSlotEnd(void) nonbanked;
extern void DebugTrap(void) nonbanked;

void FileValidateName(void) nonbanked {
    unsigned char end = FileFindSlotEnd();
    if (end < wFileCursor)
        wFileCursor = end;
    if ((unsigned char)(wFileCursor - wFileScroll) > 0x0a) {
        wFileScroll = wFileCursor;
        while ((unsigned char)(wFileCursor - wFileScroll) < 0x0a && wFileScroll)
            --wFileScroll;
    }
    if (wFileCursor == 0x1f)
        wFileScroll = 0x14;
    if (wFileCursor >= 0x20)
        DebugTrap();
}
