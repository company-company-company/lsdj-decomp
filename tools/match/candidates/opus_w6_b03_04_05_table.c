extern unsigned char wTable;
extern unsigned char wTableCol;
extern unsigned char wTableRow;
extern unsigned char wCursorMode;
extern unsigned char wSongReadBuf[];
extern unsigned char wUsedTableMap[];
extern unsigned char wTableCmdA[];
extern unsigned char wTableValueA[];
extern unsigned char wTableCmdB[];
extern unsigned char wTableValueB[];
extern unsigned char MapColXTable[];
extern unsigned char MapColWidthTable[];
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char hGameboyType;

extern void DebugTrap(void) nonbanked;
extern void SetSpriteX(unsigned char sprite, unsigned char x) nonbanked;
extern void SetSpriteTile3(unsigned char sprite) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTopBar(void);
extern void DrawAllChanStatus(void);
extern void DrawTempoField(void) nonbanked;
extern void ReadTableStep(void) nonbanked;
extern void DrawTableEnv(unsigned char value) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawCmdLetter(unsigned char cmd) nonbanked;
extern void DrawFieldValue(unsigned char cmd, unsigned char value) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;
extern void TableUpdateScreen(void) nonbanked;

void DrawTableScreen(void) nonbanked {
    unsigned char i, first, width, second, col;
    if (wTable >= 32)
        DebugTrap();
    SetSpriteX(0, 1);
    SetSpriteX(1, 4);
    SetSpriteX(2, 10);
    SetSpriteTile3(0);
    SetSpriteTile3(1);
    SetSpriteTile3(2);
    FarCall(1, (unsigned int)DrawTopBar);
    DrawTempoField();
    ReadTableStep();
    hBgDigitPalette = 4;
    hBgPalette = 1;
    wVramCursor = 0x9842;
    for (i = 0; i < 16; ++i) {
        DrawTableEnv(wSongReadBuf[i]);
        ++wVramCursor;
        DrawHexByte(wUsedTableMap[i]);
        wVramCursor += 27;
    }
    wVramCursor = 0x9847;
    for (i = 0; i < 16; ++i) {
        second = wTableCmdB[i];
        first = wTableCmdA[i];
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
        DrawCmdLetter(first);
        wVramCursor += 3;
        DrawCmdLetter(second);
        hBgDigitPalette = 4;
        hBgPalette = 1;
        wVramCursor -= 4;
        DrawFieldValue(first, wTableValueA[i]);
        wVramCursor += 2;
        DrawFieldValue(second, wTableValueB[i]);
        wVramCursor += 25;
    }
    first = wTableRow + 2;
    col = wTableCol;
    i = MapColXTable[col];
    width = MapColWidthTable[col];
    DrawTextField(i, first, width, hGameboyType ? 3 : 2);
    FarCall(0x1f, (unsigned int)DrawAllChanStatus);
    if (wCursorMode == 4)
        TableUpdateScreen();
}
