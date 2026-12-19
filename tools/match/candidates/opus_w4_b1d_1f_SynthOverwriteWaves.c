extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wOverwriteStart;
extern unsigned char wOverwriteEnd;
extern unsigned int wVramCursor;
extern void BuildOverwritePrompt(void) nonbanked;
extern void SynthDrawWaveView(void) nonbanked;
extern void DrawString(char *text) nonbanked;

void SynthOverwriteWaves(void) nonbanked {
    hBgDigitPalette = 4;
    hBgPalette = 1;
    BuildOverwritePrompt();
    wOverwriteStart = 1;
    wOverwriteEnd = 1;
    wVramCursor = 0x98a4;
    DrawString("OVERWRITE");
    wVramCursor = 0x98c4;
    DrawString("HAND-DRAWN");
    wVramCursor = 0x98e4;
    DrawString("WAVES?");
    wVramCursor = 0x9924;
    DrawString("YES");
    wVramCursor = 0x992b;
    DrawString("NO");
    SynthDrawWaveView();
}
