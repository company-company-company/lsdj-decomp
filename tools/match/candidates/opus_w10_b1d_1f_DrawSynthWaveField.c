extern unsigned char wSynthScreen;
extern unsigned int wVramCursor;
extern char TxtWaveGlyphI[];
extern char TxtWaveGlyphM[];
extern char TxtWaveGlyphK[];
extern char TxtWaveFrame[];
extern char TxtWaveUnknown[];
extern void DrawByte(unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern unsigned char SynthParamAddr(unsigned char field) nonbanked;

void DrawSynthWaveField(void) nonbanked {
    wVramCursor = 0x9849;
    switch (SynthParamAddr(0)) {
    case 0:
        DrawString(TxtWaveGlyphI);
        break;
    case 1:
        DrawString(TxtWaveGlyphM);
        break;
    case 2:
        DrawString(TxtWaveGlyphK);
        break;
    case 3:
        DrawString(TxtWaveFrame);
        DrawByte(wSynthScreen);
        break;
    default:
        DrawString(TxtWaveUnknown);
        break;
    }
}
