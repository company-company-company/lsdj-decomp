extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;

unsigned char IsBookmarked(unsigned char row) nonbanked {
    unsigned char slot = 0;
    unsigned char value;
    unsigned char *address;
    if (row == 0xff) return 0;
    do {
        address = (unsigned char *)0xaff0 + slot;
        value = ReadSongByte(0, (unsigned int)address);
        if (row < value) return 0;
        if (row == value) return 1;
    } while (++slot < 16);
    return 0;
}
