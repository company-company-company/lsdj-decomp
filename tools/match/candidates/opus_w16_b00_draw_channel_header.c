extern unsigned int wVramCursor;
extern unsigned char wShadowPal;
extern unsigned char wShadowDigitPal;
extern unsigned char wSongCol;
extern volatile sfr unsigned char hBgPalette;
extern volatile sfr unsigned char hBgDigitPalette;
extern void DrawString(const char *text) nonbanked;

void DrawChannelHeader(void) nonbanked {
    const char *name = "NOI";

    hBgDigitPalette = wShadowDigitPal;
    hBgPalette = wShadowPal;
    wVramCursor = 0x9811;
    switch (wSongCol) {
    case 0:
        name = "PU1";
        break;
    case 1:
        name = "PU2";
        break;
    case 2:
        name = "WAV";
        break;
    }
    DrawString(name);
}
