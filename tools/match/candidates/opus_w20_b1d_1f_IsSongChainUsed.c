extern unsigned char wSongCol;
extern unsigned char wColChain[4];
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char value) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void UiValidateByte(unsigned char value) nonbanked;
extern void ShowOutOfMemory(void) nonbanked;

unsigned char IsSongChainUsed(void) nonbanked {
    unsigned char chain;
    unsigned char *address;
    unsigned char first = wColChain[wSongCol];

    if (first & 0x80) first = 0;
    chain = first;
    do {
        address = (unsigned char *)0xbea2 + (chain >> 3);
        if (!(ReadSongByte(1, (unsigned int)address) & (unsigned char)(1 << (chain & 7)))) {
            FarCallArg(1, (unsigned int)UiValidateByte, chain);
            if (chain >= 128) DebugTrap();
            return chain;
        }
        if (++chain == 128) chain = 0;
    } while (chain != first);
    FarCall(1, (unsigned int)ShowOutOfMemory);
    return 255;
}
