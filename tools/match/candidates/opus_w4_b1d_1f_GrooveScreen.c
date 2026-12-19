extern unsigned char wGrooveRow;
extern unsigned char wCursorMode;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char wSelectDigitPal;
extern unsigned char wSelectPal;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char ComparePtrBytes(unsigned char *left,
                                     unsigned char *right) nonbanked;
extern unsigned char wSelTop;

void GrooveScreen(unsigned char row) nonbanked {
    unsigned char top;
    unsigned char bottom;

    unsigned char current;
    top = wCursorMode == 4 ? wSelTop : wGrooveRow;
    current = wGrooveRow;
    bottom = current;
    ComparePtrBytes(&top, &bottom);
    if (row >= top && bottom >= row) {
        hBgDigitPalette = wSelectDigitPal;
        hBgPalette = wSelectPal;
    } else if (row & 2) {
        hBgDigitPalette = 4;
        hBgPalette = 1;
    } else {
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
    }
}
