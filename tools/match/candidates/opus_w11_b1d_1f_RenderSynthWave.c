extern unsigned char wSynthRenderIdx;
extern unsigned char wSynthSignalType;
extern unsigned char wSynthSegLen1, wSynthSegLen2, wSynthSegLen3;
extern unsigned char wSynthFilterCutoff;
extern unsigned char wSynthCurveLen1[16], wSynthCurveLen2[16];
extern unsigned char wSynthCurveLen3[16], wSynthCurveCutoff[16];
extern void DebugTrap(void) nonbanked;
extern void SynthReadWaveSram(void) nonbanked;
extern void SynthRenderWaveType(void) nonbanked;
extern void SynthComposeWave(void) nonbanked;
extern void SynthApplyFilter(void) nonbanked;
extern void SynthWriteWaveCol(void) nonbanked;

void RenderSynthWave(void) nonbanked {
    if (wSynthRenderIdx >= 16) DebugTrap();
    wSynthSegLen3 = wSynthCurveLen3[wSynthRenderIdx];
    wSynthSegLen1 = wSynthCurveLen1[wSynthRenderIdx];
    wSynthSegLen2 = wSynthCurveLen2[wSynthRenderIdx];
    wSynthFilterCutoff = wSynthCurveCutoff[wSynthRenderIdx];
    if (wSynthSignalType == 3) SynthReadWaveSram();
    else SynthRenderWaveType();
    SynthComposeWave();
    SynthApplyFilter();
    SynthWriteWaveCol();
}
