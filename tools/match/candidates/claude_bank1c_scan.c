/* Bank 1C $42E9: find the next allocation-table block owned by wCompByte. */
extern unsigned char wFileBlockIdx, wCompByte;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern unsigned char FileSlotHalfBase(void) nonbanked;
extern void WriteDecompByte(unsigned char block) nonbanked;

unsigned char FileScanSlotNames(void) nonbanked {
    wFileBlockIdx = 1;
    do {
        if (wCompByte == ReadSongByte(4, (unsigned char *)0xa140 + (unsigned int)wFileBlockIdx)) {
            WriteDecompByte(wFileBlockIdx);
            return 1;
        }
        wFileBlockIdx++;
    } while (wFileBlockIdx < FileSlotHalfBase());
    return 0;
}
