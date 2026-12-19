extern unsigned char wKbdLetterPos, hGameboyType, wShadowDigitPal, wShadowPal;
extern unsigned char wNameEditBuf[];
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char ch) nonbanked;

void DrawNameEditCursor(unsigned char x, unsigned char last) nonbanked {
    if (wKbdLetterPos == last && wNameEditBuf[last]) {
        wNameEditBuf[last] = 0;
    } else if (wKbdLetterPos) {
        DrawTextField(x + wKbdLetterPos, 6, 1, hGameboyType ? 3 : 2);
        wNameEditBuf[--wKbdLetterPos] = 0;
        DrawTextField(x + wKbdLetterPos, 6, 1, hGameboyType ? 4 : 1);
    }
    GetTilemapAddr(x + wKbdLetterPos, 6);
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    DrawStringIndexed(wNameEditBuf[wKbdLetterPos] ? wNameEditBuf[wKbdLetterPos] : ' ');
}
