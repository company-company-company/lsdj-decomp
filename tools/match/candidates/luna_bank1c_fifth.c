/* Bank 1C $590B-$5949: move backward to the selected named file slot. */
extern unsigned char wFileCursor;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern unsigned char FileGetNameChar(unsigned char slot) nonbanked;
extern void DebugTrap(void) nonbanked;

void FileCopyNameToBuf(void) nonbanked {
    unsigned char slot = wFileCursor;
    unsigned char marker;
    for (;;) {
        --slot;
        if (slot == 0xff)
            goto check;
        marker = ReadSongByte(4, (unsigned char *)0xa140);
        if (marker == slot)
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
