extern void DrawString(const char *text) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;
extern unsigned char ProjSyncModeIs567(void) nonbanked;
extern unsigned char wSyncMode;
extern unsigned char wSyncMode2, wShadowDigitPal, wShadowPal, hGameboyType;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned int wVramCursor;
/* The nine strings start at SyncModeNames, six 7-byte and three 12-byte records. */
extern const char SyncModeNames[], TxtSyncLsdj[], TxtSyncMidi[], TxtSyncKeybd[], TxtSyncAnaIn[], TxtSyncAnOut[];
extern const char TxtSyncPs2[], TxtSyncTicksPerStep[], TxtSyncBlank[];

void DrawSyncField(void) nonbanked {
    wVramCursor = 0x9885;
    switch (wSyncMode) {
    case 0: DrawString(SyncModeNames); break;
    case 1: DrawString(TxtSyncLsdj); break;
    case 3: DrawString(TxtSyncMidi); break;
    case 5: DrawString(TxtSyncKeybd); break;
    case 6: DrawString(TxtSyncAnaIn); break;
    case 7: DrawString(TxtSyncAnOut); break;
    }
    wVramCursor = 0x98a0;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    if (ProjSyncModeIs567()) {
        DrawString(wSyncMode == 5 ? TxtSyncPs2 : TxtSyncTicksPerStep);
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
        DrawHexByte(wSyncMode2);
        if (hGameboyType)
            DrawTextField(11, 5, 2, 1);
    } else {
        DrawString(TxtSyncBlank);
        if (hGameboyType)
            DrawTextField(11, 5, 2, 0);
    }
}
