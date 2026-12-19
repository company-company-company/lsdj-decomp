/* Bank $1D: DrawSynthField. */
extern char SynthPhaseNames[];
extern char TxtPhaseWarp[];
extern char TxtPhaseResync[];
extern char TxtPhaseResyn2[];
extern void DrawString(char *text) nonbanked;

void DrawSynthField(unsigned char phase) nonbanked {
    switch (phase) {
    case 0: DrawString(SynthPhaseNames); break;
    case 1: DrawString(TxtPhaseWarp); break;
    case 2: DrawString(TxtPhaseResync); break;
    case 3: DrawString(TxtPhaseResyn2); break;
    }
}
