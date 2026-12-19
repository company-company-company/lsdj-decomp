/* Bank 1 $4848-$48D3: recognize the song/SRAM initialization marker. */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;

unsigned char CheckSongInitFlag(void) nonbanked {
    if (ReadSongByte(0, (unsigned char *)0xbe78) == 0x72
            && ReadSongByte(0, (unsigned char *)0xbe79) == 0x62)
        return 1;
    if (ReadSongByte(3, (unsigned char *)0xbff0) == 0x72
            && ReadSongByte(3, (unsigned char *)0xbff1) == 0x62)
        return 1;
    if (ReadSongByte(1, (unsigned char *)0xbe80) == 0x72
            && ReadSongByte(1, (unsigned char *)0xbe81) == 0x62)
        return 1;
    return 0;
}
