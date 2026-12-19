/* Bank $1D: SynthLoadWaveDataA. */
extern unsigned char wSynthCursor;
extern unsigned char SynthFieldRow[];
extern unsigned char SynthFieldX[];
extern unsigned char SynthFieldWidth[];
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void SynthLoadWaveDataA(void) nonbanked {
    unsigned char x;

    for (x = SynthFieldX[wSynthCursor];
         x < SynthFieldX[wSynthCursor] + SynthFieldWidth[wSynthCursor]; x++)
        DrawTextField(x, SynthFieldRow[wSynthCursor], 1, 1);
}
