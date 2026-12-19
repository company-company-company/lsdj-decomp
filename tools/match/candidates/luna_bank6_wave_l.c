extern void DebugTrap(void) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank,
                                   unsigned int address) nonbanked;

unsigned char ChainReadTrans(unsigned char chain,
                             unsigned char cell) nonbanked {
    unsigned char *address;

    if (chain >= 0x80)
        DebugTrap();
    address = (unsigned char *)0xa880 + ((unsigned int)chain << 4) + cell;
    return ReadSongByte(1, address);
}
