/* Mark referenced chains, then convert their transposes into octave nibbles. */
#define wDecompBuf ((unsigned char *)0xda00)
extern void MemSet(void *dest, unsigned char value, unsigned int count) nonbanked;
extern unsigned char FileUpgradeReadByte(unsigned char index) nonbanked;
extern unsigned char FarCallArg2(unsigned char bank, void *fn, unsigned char chain, unsigned char row) nonbanked;
extern void FarCallArg3(unsigned char bank, void *fn, unsigned char chain, unsigned char row, unsigned char value) nonbanked;
extern unsigned char ChainReadTrans[], ChainReadChainCell[];

void FileUpgradeClearRange(void) nonbanked {
    unsigned char i = 0, chain;
    unsigned char *used;
    unsigned char row;
    signed char transpose;
    MemSet(wDecompBuf, 0, 128);
    do {
        chain = FileUpgradeReadByte(i);
        if (chain < 128) {
            used = wDecompBuf + (unsigned int)chain;
            *used = 1;
        }
    } while (++i);
    do {
        used = wDecompBuf + (unsigned int)i;
        if (*used) {
            for (row = 0; row != 16; ++row) {
                transpose = FarCallArg2(6, ChainReadTrans, i, row);
                transpose /= 12;
                transpose = (unsigned char)(transpose * 16);
                FarCallArg3(6, ChainReadChainCell, i, row, transpose);
            }
        }
    } while (++i != 128);
}
