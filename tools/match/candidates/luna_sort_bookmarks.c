extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteBookmarkByte(unsigned int address, unsigned char value) nonbanked;

void SortBookmarks(void) nonbanked {
    unsigned char swapped;
    unsigned char pass;
    do {
        pass = 15;
        swapped = 0;
        do {
            unsigned char previous;
            unsigned char current;
            unsigned char *address;
            unsigned int previousAddress;
            address = (unsigned char *)0xaff0 + pass;
            previousAddress = (unsigned int)(address - 1);
            previous = ReadSongByte(0, (unsigned int)previousAddress);
            current = ReadSongByte(0, (unsigned int)address);
            if (current < previous) {
                swapped = 1;
                WriteBookmarkByte((unsigned int)previousAddress, current);
                WriteBookmarkByte((unsigned int)address, previous);
            }
        } while (--pass);
    } while (swapped);
}
