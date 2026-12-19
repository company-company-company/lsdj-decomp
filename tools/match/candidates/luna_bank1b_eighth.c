extern unsigned int VramCursor;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern volatile sfr unsigned char BgDigitPalette;
extern volatile sfr unsigned char BgPalette;
extern void DrawPrelistenField(void) nonbanked;

void ProjDrawSyncLabel(void) nonbanked {
    VramCursor = 0x9900;
    VramCursor += 0x2a;
    BgDigitPalette = wShadowDigitPal;
    BgPalette = wShadowPal;
    DrawPrelistenField();
}
