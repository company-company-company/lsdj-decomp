extern unsigned char wSynthFilterCutoff;
extern unsigned char wSynthFilterType;
extern void ClearSynthWaveBufs2(void) nonbanked;
extern void SynthFilterPass(void) nonbanked;
extern void ClearSynthWaveBufs(void) nonbanked;

void SynthApplyFilter(void) nonbanked {
    if (wSynthFilterCutoff) {
        switch (wSynthFilterType) {
        case 2: ClearSynthWaveBufs2(); break;
        case 3: SynthFilterPass(); break;
        default: ClearSynthWaveBufs(); break;
        }
    }
}
