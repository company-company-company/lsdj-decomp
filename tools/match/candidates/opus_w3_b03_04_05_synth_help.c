/* GetSynthFieldHelp: show the help line for the selected synth parameter. */

extern unsigned char wSynthCursor;
extern char TxtSignalWave[];
extern char TxtHelpFilterType[];
extern char TxtHelpDistMode[];
extern char TxtHelpCompress[];
extern char TxtHelpSignalVol[];
extern char TxtHelpCutoff[];
extern char TxtHelpResonance[];
extern char TxtHelpVertShift[];
extern char TxtHelpLimit[];
extern void DebugTrap(void) nonbanked;
extern void ShowMessage(char *text) nonbanked;

void GetSynthFieldHelp(void) nonbanked {
    char *text = 0;

    switch (wSynthCursor) {
    case 0: text = TxtSignalWave; break;
    case 1: text = TxtHelpFilterType; break;
    case 2: text = TxtHelpDistMode; break;
    case 3: case 9: case 15: text = TxtHelpCompress; break;
    case 4: case 10: text = TxtHelpSignalVol; break;
    case 5: case 11: text = TxtHelpCutoff; break;
    case 6: case 12: text = TxtHelpResonance; break;
    case 7: case 13: text = TxtHelpVertShift; break;
    case 8: case 14: text = TxtHelpLimit; break;
    default: DebugTrap();
    }
    ShowMessage(text);
}
