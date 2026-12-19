extern unsigned char wMsgTimer, wMsgPanelShown, wSelectDigitPal, wSelectPal;
extern unsigned char *wMsgStrPtr;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void DrawStringIndexed(unsigned char tile) nonbanked;
extern unsigned char wSelectHeld, wColorSet_p1;
extern const char BlankPanel[];
extern void DrawString(const char *text) nonbanked;
extern void DrawTopBar(void) nonbanked;

void UiUpdateMessage(void) nonbanked {
    unsigned char i;
    if (wSelectHeld && !wColorSet_p1)
        return;
    if (wMsgStrPtr) {
        if (!wMsgTimer) {
            hBgDigitPalette = wSelectDigitPal;
            hBgPalette = wSelectPal;
            wVramCursor = 0x9800;
            for (i = 0; i < 20; ++i)
                DrawStringIndexed(wMsgStrPtr[i]);
            wMsgTimer = 10;
            wMsgStrPtr += 20;
            if (!*wMsgStrPtr) {
                wColorSet_p1 = 0;
                wMsgStrPtr = 0;
                wMsgTimer = 150;
            } else {
                wMsgStrPtr -= 19;
            }
        }
        --wMsgTimer;
    } else if (wMsgTimer && !--wMsgTimer) {
        if (wMsgPanelShown) {
            hBgDigitPalette = 4;
            hBgPalette = 1;
            wVramCursor = 0x998f;
            DrawString(BlankPanel);
        } else {
            DrawTopBar();
        }
    }
}
