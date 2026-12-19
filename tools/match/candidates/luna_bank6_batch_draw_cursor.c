extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern unsigned int VramCursor;
extern void DrawString(char *text) nonbanked;

void DrawStringAtCursor(char *text) nonbanked {
    BgDigitPalette = 4;
    BgPalette = 1;
    VramCursor = 0x99b0;
    DrawString(text);
}
