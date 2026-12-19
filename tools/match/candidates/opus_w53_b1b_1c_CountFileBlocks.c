/* Count allocation entries belonging to each of the 32 file slots. */
extern unsigned char wFileBlockCounts[32];
extern unsigned char *wFileBlockCountPtr;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void MemSet(void *dest, unsigned char value, unsigned int count) nonbanked;

void CountFileBlocks(void) nonbanked {
    unsigned char *p;
    unsigned char slot;
    p = (unsigned char *)0xa141;
    MemSet(wFileBlockCounts, 0, 0x20);
    while ((unsigned long)p != 0xa200) {
        slot = ReadSongByte(4, p++);
        if (slot < 0x20) {
            wFileBlockCountPtr = wFileBlockCounts + slot;
            slot = *wFileBlockCountPtr + 1;
            *wFileBlockCountPtr = slot;
        }
    }
}
