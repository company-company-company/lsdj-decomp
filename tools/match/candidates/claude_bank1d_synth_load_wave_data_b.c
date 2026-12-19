/* Bank $1D: SynthLoadWaveDataB. */
extern unsigned char hGameboyType;
extern unsigned char wSynthCursor;
extern unsigned char SynthFieldRow[];
extern unsigned char SynthFieldX[];
extern unsigned char SynthFieldWidth[];
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void SynthLoadWaveDataB(void) nonbanked {
    unsigned char x;
    unsigned char palette;

    for (x = SynthFieldX[wSynthCursor];
         x < SynthFieldX[wSynthCursor] + SynthFieldWidth[wSynthCursor]; x++) {
        if (hGameboyType) palette = 3;
        else palette = 2;
        DrawTextField(x, SynthFieldRow[wSynthCursor], 1, palette);
    }
}
