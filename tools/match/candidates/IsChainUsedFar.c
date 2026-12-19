extern unsigned char FarCallArgByte(unsigned char bank, unsigned int address,
                                    unsigned char value) nonbanked;
extern unsigned char IsChainUsed(unsigned char chain) nonbanked;

unsigned char IsChainUsedFar(unsigned char chain) nonbanked {
    return FarCallArgByte(1, (unsigned int)IsChainUsed, chain);
}
