extern void DebugTrap(void) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

void ChainReadChainCell(unsigned char chain,
                        unsigned char cell,
                        unsigned char value) nonbanked {
    unsigned char *address;

    if (chain >= 0x80)
        DebugTrap();
    if (cell >= 0x10)
        DebugTrap();
    address = (unsigned char *)0xa880 + ((unsigned int)chain << 4) + cell;
    WriteSongByte(1, address, value);
}
