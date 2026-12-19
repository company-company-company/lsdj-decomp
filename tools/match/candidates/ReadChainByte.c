extern unsigned char ReadSongByteRaw(unsigned char bank, unsigned int address) nonbanked;

unsigned char ReadChainByte(unsigned char chain, unsigned char row) nonbanked {
    unsigned char *base = (unsigned char *)0xa080 + ((unsigned int)chain << 4);
    return ReadSongByteRaw(1, (unsigned int)(base + row));
}
