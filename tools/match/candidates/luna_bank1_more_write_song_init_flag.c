/* Bank 1 $48D4-$493A: write the two-byte SRAM initialization markers. */
extern void WriteSongByte(unsigned char bank, unsigned char *address,
                          unsigned char value) nonbanked;

void WriteSongInitFlag(void) nonbanked {
    WriteSongByte(0, (unsigned char *)0xbe78, 0x72);
    WriteSongByte(0, (unsigned char *)0xbe79, 0x62);
    WriteSongByte(1, (unsigned char *)0xbe80, 0x72);
    WriteSongByte(1, (unsigned char *)0xbe81, 0x62);
    WriteSongByte(3, (unsigned char *)0xbff0, 0x72);
    WriteSongByte(3, (unsigned char *)0xbff1, 0x62);
}
