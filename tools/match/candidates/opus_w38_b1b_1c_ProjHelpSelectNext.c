extern unsigned char wHelpCursorRow;
extern void ProjDrawHelpEntry(unsigned char selected) nonbanked;

void ProjHelpSelectNext(void) nonbanked {
    if ((unsigned int)wHelpCursorRow == 9)
        return;
    ProjDrawHelpEntry(1);
    ++wHelpCursorRow;
    ProjDrawHelpEntry(0);
}
