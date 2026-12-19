extern unsigned char wPlayMode;
extern unsigned char wFrameCounterHi;
extern unsigned char wFrameCounter;
extern unsigned char wProjDrawScratch;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void DrawFormat(char *format, unsigned int value) nonbanked;
extern void DrawDecimalField(unsigned char value) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern unsigned int VramCursor;

void DrawSyncSubSetting(void) nonbanked {
    VramCursor = 0x9a00;
    BgDigitPalette = 4;
    BgPalette = 1;
    if (wPlayMode) {
        DrawFormat((char *)0x5c03, wFrameCounterHi);
        DrawDecimalField(wFrameCounter);
        wProjDrawScratch = 0x0c;
        if (wFrameCounterHi > 9) wProjDrawScratch = 0x0d;
        else DrawStringTile20();
        DrawStringTile20();
        DrawStringTile20();
    } else {
        DrawFormat((char *)0x5c0c, ReadSongByte(1, 0xbfb2));
        DrawDecimalField(ReadSongByte(1, 0xbfb3));
    }
}
