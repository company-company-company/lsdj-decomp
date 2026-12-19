/* Bank 1C $4969: count used blocks in the allocation table. */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;

unsigned char FileListSlots(void) nonbanked {
    unsigned char *p;
    unsigned char used;
    p = (unsigned char *)0xa141;
    used = 0;
    while ((unsigned long)p != 0xa200) {
        if (ReadSongByte(4, p++) != 0xff)
            used++;
    }
    return used;
}
