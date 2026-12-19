/* The song screen uses sixteen bookmark slots in bank zero. */
extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;

void WriteBookmarkByte(unsigned int address, unsigned char value) nonbanked {
    if (address <= (unsigned int)0xafef) {
        DebugTrap();
    }
    if (address > (unsigned int)0xafff) {
        DebugTrap();
    }
    WriteSongByte(0, address, value);
}
