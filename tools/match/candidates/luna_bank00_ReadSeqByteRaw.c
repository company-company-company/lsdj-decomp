/* Bank-0 ReadSeqByteRaw: read song[step][channel] without the checked wrapper. */

extern unsigned char ReadSongByteRaw(unsigned char bank,
                                     unsigned int address) nonbanked;

unsigned char ReadSeqByteRaw(unsigned char channel,
                             unsigned char step) nonbanked {
    unsigned char *address = (unsigned char *)0xb290 +
                            ((unsigned int)step << 2);
    return ReadSongByteRaw(0, address + channel);
}
