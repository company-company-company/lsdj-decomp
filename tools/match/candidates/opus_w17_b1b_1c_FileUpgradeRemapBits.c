extern const unsigned char RemapBitsTable[8];

unsigned char FileUpgradeRemapBits(unsigned char input) nonbanked {
    unsigned char value = input;
    unsigned int low = RemapBitsTable[value & 0x07];
    value &= 0xf0;
    return value | low;
}
