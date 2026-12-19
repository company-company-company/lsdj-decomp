extern unsigned char wChanVibShape[], wChanVibSpeed[];
extern unsigned char wFxCommand_p1, wNoiPitchFrac, wNoiVibPrevOfs;
extern void SndClampNoteRange(unsigned char delta) nonbanked;
extern unsigned char SndStepPitchVibNoi(void) nonbanked;

void SndStepNoisePitch(void) nonbanked {
    unsigned char delta = wChanVibShape[3];
    unsigned char negative, offset;
    if (delta) {
        if (wFxCommand_p1) {
            wFxCommand_p1 = 0;
            wNoiPitchFrac = 0;
        } else {
            negative = delta & 0x80;
            if (negative)
                delta = -delta;
            delta += wNoiPitchFrac;
            wNoiPitchFrac = delta;
            wNoiPitchFrac &= 3;
            delta >>= 2;
            if (negative)
                delta = -delta;
            SndClampNoteRange(delta);
        }
    }
    if (wChanVibSpeed[7]) {
        offset = SndStepPitchVibNoi();
        SndClampNoteRange(offset - wNoiVibPrevOfs);
        wNoiVibPrevOfs = offset;
    }
}
