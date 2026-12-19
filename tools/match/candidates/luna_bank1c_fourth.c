/* Bank 1C $58C1-$590A: find the next matching file slot name. */
extern unsigned char wFileCursor;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern unsigned char FileFindSlotEnd(void) nonbanked;
extern unsigned char FileGetNameChar(unsigned char slot) nonbanked;
extern void DebugTrap(void) nonbanked;

void FileMatchName(void) nonbanked {
    unsigned char slot = wFileCursor;
    unsigned char end;
    unsigned char value;
    for (;;) {
        ++slot;
        if (slot >= 0x20)
            goto check;
        end = FileFindSlotEnd();
        ++end;
        if (end < slot)
            goto check;
        value = ReadSongByte(4, (unsigned char *)0xa140);
        if (value == slot)
            break;
        if (FileGetNameChar(slot) != 0)
            continue;
        break;
    }
    wFileCursor = slot;
check:
    if (wFileCursor >= 0x20)
        DebugTrap();
}
