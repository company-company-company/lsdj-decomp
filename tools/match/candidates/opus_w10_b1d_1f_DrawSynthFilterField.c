extern unsigned int wVramCursor;
extern unsigned char SynthSignalIsFrame(void) nonbanked;
extern unsigned char SynthParamAddr(unsigned char field) nonbanked;
extern void DrawString(char *text) nonbanked;

void DrawSynthFilterField(void) nonbanked {
    wVramCursor = 0x9868;
    if (SynthSignalIsFrame()) {
        DrawString("-----");
        return;
    }
    switch (SynthParamAddr(1)) {
    case 0: DrawString(" LOWP"); break;
    case 1: DrawString("HIGHP"); break;
    case 2: DrawString("BANDP"); break;
    case 3: DrawString(" ALLP"); break;
    case 4: DrawString("NOTCH"); break;
    }
}
