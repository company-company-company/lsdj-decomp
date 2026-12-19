extern unsigned int wVramCursor;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char wChainRow;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern void DrawString(const unsigned char *text) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;

void WriteChainTranspose(void) nonbanked {
    unsigned char row;
    wVramCursor = 0x9851;
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    DrawString((const unsigned char *)0x5652);
    row = wChainRow;
    DrawByte(row);
}
