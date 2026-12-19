/* Bank 1C $40F2: is the SRAM file space initialized? */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern unsigned char CheckFileMagic64(void) nonbanked;

unsigned char CheckFileMagicAll(void) nonbanked {
    if (!CheckFileMagic64())
        return 0;
    if (ReadSongByte(0x0c, (unsigned char *)0xa13e) == 'j'
        && ReadSongByte(0x0c, (unsigned char *)0xa13f) == 'k'
        && ReadSongByte(0x08, (unsigned char *)0xbe78) == 'r'
        && ReadSongByte(0x08, (unsigned char *)0xbe79) == 'b')
        return 1;
    return 0;
}
