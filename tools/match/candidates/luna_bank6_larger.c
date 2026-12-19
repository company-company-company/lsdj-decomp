extern void SetOAMByte(unsigned int address, unsigned char value) nonbanked;

void ChainScanCmd(unsigned char first, unsigned char second) nonbanked {
    unsigned char i = 3;

    while ((unsigned int)i != 11) {
        SetOAMByte((unsigned char)(i * 4 + 1), first);
        ++i;
    }
    while ((unsigned int)i != 19) {
        SetOAMByte((unsigned char)(i * 4 + 1), second);
        ++i;
    }
}
