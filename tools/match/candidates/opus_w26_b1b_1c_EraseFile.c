/* Bank 1C $4D58: FILE erase: free the slot's blocks and name, fix the open-slot index. */
extern unsigned char wCompByte;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned char *address, unsigned char value) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void FreeFileBlocks(unsigned char slot) nonbanked;
extern void EraseFileName(unsigned char slot) nonbanked;

void EraseFile(unsigned char slot) nonbanked {
    if (slot >= 0x20)
        DebugTrap();
    FreeFileBlocks(slot);
    EraseFileName(slot);
    wCompByte = ReadSongByte(4, (unsigned char *)0xa140);
    if (wCompByte != 0xff) {
        if (wCompByte == slot)
            wCompByte = 0xff;
        else if (slot < wCompByte)
            wCompByte--;
    }
    if (wCompByte >= 0x20 && wCompByte != 0xff)
        DebugTrap();
    WriteSongByte(4, (unsigned char *)0xa140, wCompByte);
}
