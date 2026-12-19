/* Bank 1C $595F-$59E5: calculate compressed song size in bytes. */
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;

unsigned int FileCalcCompressedSize(void) nonbanked {
    unsigned int blocks;
    blocks = ReadSongByte(1, (unsigned char *)0xbfb2);
    blocks -= ReadSongByte(1, (unsigned char *)0xbfca);
    blocks *= 60u;
    blocks += ReadSongByte(1, (unsigned char *)0xbfb3);
    blocks -= ReadSongByte(1, (unsigned char *)0xbfcb);
    return blocks;
}
