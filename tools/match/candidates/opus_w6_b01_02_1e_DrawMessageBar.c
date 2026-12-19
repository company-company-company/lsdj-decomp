extern unsigned char wMsgTimer, wMsgPanelShown, wSelectDigitPal, wSelectPal;
extern unsigned char *wMsgStrPtr;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void DrawStringIndexed(unsigned char tile) nonbanked;
extern unsigned char wStrBuffer[];
extern const unsigned char MessageAttrs[];
extern volatile sfr unsigned char rVBK, hGameboyType;
extern void CopyToBgTilemap(unsigned char x, unsigned char y, unsigned char width,
                            unsigned char height, const unsigned char *data) nonbanked;

void DrawMessageBar(void) nonbanked {
    unsigned char i;
    unsigned int saved;
    wMsgPanelShown = 0;
    wMsgStrPtr = &wStrBuffer[0];
    for (i = 0; i < 20; ++i) {
        if (!wStrBuffer[i]) {
            while (i < 20)
                wStrBuffer[i++] = ' ';
            wStrBuffer[i] = 0;
            break;
        }
    }
    if (hGameboyType) {
        rVBK = 1;
        CopyToBgTilemap(0, 0, 20, 1, MessageAttrs);
        rVBK = 0;
    }
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    saved = wVramCursor;
    wVramCursor = 0x9800;
    for (i = 0; i < 20; ++i)
        DrawStringIndexed(wMsgStrPtr[i]);
    wVramCursor = saved;
    wMsgTimer = 50;
}
