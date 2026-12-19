extern unsigned char wCurrentScreen, wPhraseDrawMode;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette, hGameboyType;
extern unsigned int wVramCursor;
extern const unsigned char *wStringSrc;
extern const char TxtSpaces13[];
extern const unsigned char IdentityCharMap[], UiCharMap[];
extern void DrawString(const char *text) nonbanked;
extern void DrawStringIndexed(unsigned char tile) nonbanked;

void ScreenPreDraw(void) nonbanked {
    if (wCurrentScreen == 8)
        return;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    wVramCursor = 0x9822;
    DrawString(TxtSpaces13);
    wStringSrc = IdentityCharMap;
    hBgPalette = hGameboyType ? 0x48 : 0xd2;
    switch (wCurrentScreen) {
    case 1:
        if (wPhraseDrawMode) {
            wVramCursor = 0x9822;
            DrawStringIndexed(0x10);
            DrawStringIndexed(0x11);
            DrawStringIndexed(0x12);
            DrawStringIndexed(0x10);
            DrawStringIndexed(0x11);
            DrawStringIndexed(0x12);
            wVramCursor = 0x9829;
            DrawStringIndexed(0x13);
            DrawStringIndexed(0x14);
            DrawStringIndexed(0x15);
            DrawStringIndexed(0x16);
            DrawStringIndexed(0x17);
        } else {
            wVramCursor = 0x9822;
            DrawStringIndexed(0x10);
            DrawStringIndexed(0x11);
            DrawStringIndexed(0x12);
            wVramCursor = 0x9826;
            DrawStringIndexed(0x13);
            DrawStringIndexed(0x14);
            DrawStringIndexed(0x15);
            DrawStringIndexed(0x16);
            DrawStringIndexed(0x17);
        }
        break;
    case 3:
        wVramCursor = 0x9822;
        DrawStringIndexed(0x18);
        DrawStringIndexed(0x19);
        wVramCursor = 0x9825;
        DrawStringIndexed(0x1a);
        DrawStringIndexed(0x1b);
        break;
    case 5:
        wVramCursor = 0x9822;
        DrawStringIndexed(0x1c);
        DrawStringIndexed(0x1d);
        wVramCursor = 0x9825;
        DrawStringIndexed(0x1a);
        DrawStringIndexed(0x1b);
        DrawStringIndexed(0x16);
        DrawStringIndexed(0x17);
        wVramCursor = 0x982b;
        DrawStringIndexed(0x16);
        DrawStringIndexed(0x17);
        break;
    case 2:
        wVramCursor = 0x9822;
        DrawStringIndexed(0x1e);
        DrawStringIndexed(0x1f);
        DrawStringIndexed(0x20);
        DrawStringIndexed(0x21);
        DrawStringIndexed(0x22);
        break;
    case 12:
        wVramCursor = 0x9822;
        DrawStringIndexed(0x23);
        DrawStringIndexed(0x24);
        wVramCursor = 0x9826;
        DrawStringIndexed(0x25);
        DrawStringIndexed(0x26);
        break;
    case 4:
        wVramCursor = 0x9823;
        DrawStringIndexed(0x27);
        DrawStringIndexed(0x28);
        wVramCursor = 0x9826;
        DrawStringIndexed(0x27);
        DrawStringIndexed(0x29);
        wVramCursor = 0x9829;
        DrawStringIndexed(0x2a);
        DrawStringIndexed(0x2b);
        wVramCursor = 0x982c;
        DrawStringIndexed(0x2c);
        DrawStringIndexed(0x2d);
        break;
    }
    wStringSrc = UiCharMap - 32;
    hBgDigitPalette = 4;
    hBgPalette = 1;
}
