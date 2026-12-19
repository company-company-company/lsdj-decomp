extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

unsigned char CheckJkMarker(void) nonbanked {
    if (ReadSongByte(4, 0xa13e) != 0x6a) return 0;
    if (ReadSongByte(4, 0xa13f) != 0x6b) return 0;
    return 1;
}
