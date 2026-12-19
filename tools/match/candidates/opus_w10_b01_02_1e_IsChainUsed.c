#define USED_CHAIN_MAP ((const unsigned char *)0xbea2)

extern unsigned char ReadSongByte(unsigned char bank, const unsigned char *address) nonbanked;
extern void DebugTrap(void) nonbanked;

unsigned char IsChainUsed(unsigned char chain) nonbanked {
    unsigned char value;
    if (chain >= 0x80)
        DebugTrap();
    value = ReadSongByte(1, USED_CHAIN_MAP + (chain >> 3));
    return value & (1 << (chain & 7));
}
