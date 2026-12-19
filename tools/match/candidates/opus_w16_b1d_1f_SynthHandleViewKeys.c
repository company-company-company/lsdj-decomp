extern unsigned char wSynthScreen;
extern unsigned char wOverwriteEnd;
extern unsigned char wAPressEnabled;
extern unsigned char wButtons;
extern unsigned char wOverwriteStart;
extern void RedrawScreenFar(void) nonbanked;
extern void SynthDrawWaveView(void) nonbanked;

extern void SynthCopyParam(unsigned char bit) nonbanked;

void SynthHandleViewKeys(void) nonbanked {
    if (wAPressEnabled) {
        switch (wButtons) {
        case 0x20:
            wOverwriteStart = 0;
            RedrawScreenFar();
            break;
        case 0x02:
            wOverwriteEnd = 0;
            SynthDrawWaveView();
            break;
        case 0x01:
            wOverwriteEnd = 1;
            SynthDrawWaveView();
            break;
        case 0x10:
            if (!wOverwriteEnd) SynthCopyParam(wSynthScreen);
            wOverwriteStart = 0;
            RedrawScreenFar();
            break;
        }
    }
}
