/* Bank 1C $4862: highest file slot that owns a block in the allocation table ($FF if none). */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;

unsigned char FileFindSlotEnd(void) nonbanked {
    unsigned char *p;
    unsigned char last;
    unsigned char slot;
    p = (unsigned char *)0xa141;
    last = 0xff;
    while ((unsigned long)p < 0xa200) {
        slot = ReadSongByte(4, p);
        if (slot < 0x20) {
            if (last == 0xff)
                last = slot;
            else if (last < slot)
                last = slot;
        }
        p++;
    }
    return last;
}
