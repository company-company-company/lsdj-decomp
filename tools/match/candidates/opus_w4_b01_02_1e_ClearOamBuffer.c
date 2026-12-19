extern unsigned char wSpriteWavY[];
extern volatile unsigned char wOamDirty;
extern volatile sfr unsigned char rLCDC;
extern void MemSet(void *dst, unsigned char value, unsigned int count) nonbanked;
extern void WriteVramByteSafe(unsigned char *address, unsigned char value) nonbanked;

void ClearOamBuffer(void) nonbanked {
    unsigned int address;
    MemSet(wSpriteWavY, 0, 160);
    wOamDirty = 1;
    for (address = 0x8000; address != 0x8030; ++address)
        WriteVramByteSafe((unsigned char *)address, 0);
    for (address = 0x8050; address != 0x8060; ++address)
        WriteVramByteSafe((unsigned char *)address, (address & 2) ? 0x60 : 0);
    wSpriteWavY[1] = 0x90;
    wSpriteWavY[5] = 0x98;
    wSpriteWavY[6] = 1;
    wSpriteWavY[9] = 0xa0;
    wSpriteWavY[10] = 2;
    while (wOamDirty) {}
    rLCDC |= 2;
}
