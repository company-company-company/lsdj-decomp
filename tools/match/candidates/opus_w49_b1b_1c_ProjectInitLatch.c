/* Route project help input according to whether an entry is open. */
extern unsigned char wHelpOpenEntry, wButtons, wAPressEnabled;
extern void ProjHelpSelectNext(void) nonbanked;
extern void ProjHelpSelectPrev(void) nonbanked;
extern void ProjHelpOpenSelected(void) nonbanked;
extern void GotoProjectScreen(void) nonbanked;
extern void ProjHelpReset(void) nonbanked;

unsigned char ProjectInitLatch(void) nonbanked {
    unsigned char selecting = wHelpOpenEntry == 0;
    switch (wButtons) {
    case 8:
        if (selecting)
            ProjHelpSelectNext();
        break;
    case 4:
        if (selecting)
            ProjHelpSelectPrev();
        break;
    case 16:
        if (wAPressEnabled && selecting)
            ProjHelpOpenSelected();
        break;
    case 32:
        if (wAPressEnabled) {
            if (selecting)
                GotoProjectScreen();
            else
                ProjHelpReset();
        }
        break;
    }
    return 1;
}
