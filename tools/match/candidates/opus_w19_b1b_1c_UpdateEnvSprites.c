extern void SetOAMByte(unsigned int offset, unsigned char value) nonbanked;

void UpdateEnvSprites(void) nonbanked {
    unsigned char i, offset;
    for (i = 0; i != 8; ++i) {
        offset = i << 2;
        SetOAMByte((unsigned char)(offset + 12), 64);
        SetOAMByte((unsigned char)(offset + 13), (i << 3) + 48);
        SetOAMByte((unsigned char)(offset + 14), i + 6);
    }
}
