extern volatile sfr unsigned char hFxValue;
extern volatile sfr unsigned char rIE;
extern volatile sfr unsigned char rSTAT;
extern unsigned char wSyncSerialIeMask;
extern const unsigned char SpeedGlyphTiles[];
extern void SndWritePanning(unsigned char value) nonbanked;
extern void SetInterruptEnable(unsigned char mask) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;

void FxCmd_O(void) nonbanked {
    SndWritePanning(hFxValue);
}

void SndEnableLcdInts(void) nonbanked {
    SetInterruptEnable(rIE | 0x04 | wSyncSerialIeMask);
}

unsigned char GfxReadVramByte(unsigned char *address) nonbanked {
    unsigned char status;
    do {
        status = rSTAT;
    } while (status & 0x02);
    return *address;
}

void DrawSpeedGlyph(unsigned char speed) nonbanked {
    unsigned char tile;
    speed &= 0x07;
    tile = SpeedGlyphTiles[speed];
    DrawStringIndexed(tile);
    DrawStringIndexed(tile);
}
