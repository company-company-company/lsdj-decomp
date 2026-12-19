extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char hGameboyType;
extern unsigned char wChain, wChainRow, wChainCol;
extern unsigned int wVramCursor;
extern unsigned char wChainPhraseBuf[16];
extern unsigned char wChainTransposeBuf[16];
extern unsigned char wChainColTable[2];
extern char TxtDashes2[];
extern void DebugTrap(void) nonbanked;
extern void SetSpriteX(unsigned char sprite, unsigned char x) nonbanked;
extern void SetSpriteTile3(unsigned char sprite) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTopBar(void);
extern void DrawAllChanStatus(void);
extern void DrawTempoField(void) nonbanked;
extern void WriteChainTranspose(void) nonbanked;
extern void LoadChainRow(void) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void DrawChainScreen(void) nonbanked {
    unsigned char i;
    unsigned char value;
    unsigned char palette;
    unsigned char row;
    unsigned char x;

    if (wChain & 0x80)
        DebugTrap();
    SetSpriteX(0, 1);
    SetSpriteTile3(0);
    FarCall(1, (unsigned int)DrawTopBar);
    DrawTempoField();
    WriteChainTranspose();
    LoadChainRow();
    hBgDigitPalette = 4;
    hBgPalette = 1;

    wVramCursor = 0x9841;
    for (i = 0;; i++) {
        value = wChainPhraseBuf[i];
        if (value == 0xff) {
            DrawString(TxtDashes2);
        } else {
            DrawStringTile20();
            DrawHexByte(value);
        }
        if (i == 15)
            break;
        wVramCursor += 0x1d;
    }
    wVramCursor = 0x9845;
    for (i = 0;; i++) {
        DrawHexByte(wChainTransposeBuf[i]);
        if (i == 15)
            break;
        wVramCursor += 0x1e;
    }

    {
        unsigned char check = wChainRow;
        if (check & 0xf0)
            DebugTrap();
    }
    palette = hGameboyType ? 3 : 2;
    row = wChainRow + 2;
    x = wChainColTable[wChainCol];
    DrawTextField(x, row, 2, palette);
    FarCall(0x1f, (unsigned int)DrawAllChanStatus);
}
