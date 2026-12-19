extern unsigned char wChanChord[], wChanChordPhase[], wNoiChordPrevOfs;
extern void SndClampNoteRange(unsigned char delta) nonbanked;

void SndTableStepDispatch(void) nonbanked {
    unsigned char chord = wChanChord[3];
    if (chord) {
        switch (wChanChordPhase[3]) {
        case 0:
            wChanChordPhase[3] = 1;
            wNoiChordPrevOfs = 0;
            break;
        case 1:
            wChanChordPhase[3] = 2;
            chord >>= 4;
            SndClampNoteRange(chord);
            wNoiChordPrevOfs = chord;
            break;
        case 2:
            if ((chord & (unsigned char)0x0f) != 0) {
                wChanChordPhase[3] = 3;
                chord &= 0x0f;
                SndClampNoteRange(chord - wNoiChordPrevOfs);
                wNoiChordPrevOfs = chord;
                break;
            }
            /* A two-note chord returns to the root here. */
        case 3:
            wChanChordPhase[3] = 1;
            SndClampNoteRange(-wNoiChordPrevOfs);
            wNoiChordPrevOfs = 0;
            break;
        }
    }
}
