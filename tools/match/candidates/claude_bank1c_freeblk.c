/* Bank 1C $49D4: release every allocation-table block owned by slot. */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern void DebugTrap(void) nonbanked;

void FreeFileBlocks(unsigned char slot) nonbanked {
    unsigned char *p;
    p = (unsigned char *)0xa141;
    if (slot >= 0x20)
        DebugTrap();
    while ((unsigned long)p < 0xa200) {
        if (slot == ReadSongByte(4, p))
            WriteSongByte(4, p, 0xff);
        p++;
    }
}
