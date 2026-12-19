extern unsigned int wVramCursor;
/* The song title pointer and file padding count share the top-bar scratch word. */
extern const char *wTopBarDrawScratch;
extern unsigned int wTopBarPadding;
extern const char *wMsgStrPtr;
extern unsigned char wCurrentScreen, wLiveMode, wChain, wPhrase, wTable, wInstrument;
extern unsigned char wSynth, wSynthScreen, wGroove;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette, hGameboyType, rVBK;
extern const char BarLive[], BarSong[], BarChain[], BarPhrase[], BarTable[], BarProject[];
extern const char BarFile[], BarInstr[], BarWave[], BarSynth[], BarGroove[], wTopBarStr[];
extern const unsigned char BarAttrs[];
extern void CopyToBgTilemap(unsigned char x, unsigned char y, unsigned char width,
                            unsigned char height, const unsigned char *data) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char CheckFileMagic64(void) nonbanked;
extern unsigned int StringLength(const char *text) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawStringIndexed(unsigned char tile) nonbanked;
extern void DrawChannelHeader(void) nonbanked;

void DrawTopBar(void) nonbanked {
    unsigned char i;
    wVramCursor = 0x9800;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    if (wMsgStrPtr)
        return;
    if (wCurrentScreen != 13 && wCurrentScreen != 9 && hGameboyType) {
        rVBK = 1;
        CopyToBgTilemap(0, 0, 20, 1, BarAttrs);
        rVBK = 0;
    }
    wVramCursor = 0x9800;
    switch (wCurrentScreen) {
    case 4:
        if (wLiveMode)
            wTopBarDrawScratch = BarLive;
        else
            wTopBarDrawScratch = BarSong;
        DrawString(wTopBarDrawScratch);
        break;
    case 3:
        DrawString(BarChain);
        DrawHexByte(wChain);
        break;
    case 1:
        DrawString(BarPhrase);
        DrawHexByte(wPhrase);
        break;
    case 5:
        DrawString(BarTable);
        DrawHexByte(wTable);
        break;
    case 9:
        DrawString(BarProject);
        if (FarCallByte(0x1c, (unsigned int)CheckFileMagic64))
            DrawString(wTopBarStr);
        break;
    case 13:
        DrawString(BarFile);
        DrawString(wTopBarStr);
        for (i = 0; ; ++i) {
            wTopBarPadding = 12 - StringLength(wTopBarStr);
            if (i == wTopBarPadding)
                break;
            DrawStringTile20();
        }
        break;
    case 6:
        DrawString(BarInstr);
        DrawHexByte(wInstrument);
        break;
    case 8:
        DrawString(BarWave);
        DrawHexByte(wSynth);
        break;
    case 10:
        DrawString(BarSynth);
        DrawByte(wSynthScreen);
        break;
    case 2:
        DrawString(BarGroove);
        DrawHexByte(wGroove);
        break;
    }
    while (wVramCursor < 0x9811)
        DrawStringIndexed(' ');
    if (wCurrentScreen != 9 && wCurrentScreen != 13)
        DrawChannelHeader();
}
