extern unsigned int wVramCursor;
extern unsigned char wShadowPal;
extern unsigned char wShadowDigitPal;
extern volatile sfr unsigned char hBgPalette;
extern volatile sfr unsigned char hBgDigitPalette;
extern unsigned int GetTempoTimerValue(void) nonbanked;
extern void DrawTempo(unsigned int value) nonbanked;

void DrawTempoField(void) nonbanked {
    wVramCursor = 0x9891;
    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    DrawTempo(GetTempoTimerValue());
}
