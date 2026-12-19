extern unsigned int wVramCursor;
extern const char TxtCartTest[], TxtRom[], TxtRomOk[], TxtRomFail[], TxtRomError[], TxtRomAdvice[];
extern const char TxtSram[], TxtSramOk[], TxtSramFail[], TxtSramError[], TxtSramAdvice[];
extern void DrawString(const char *text) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char CheckRomChecksum(void) nonbanked;
extern unsigned char UiTestSramLo(void) nonbanked;
extern unsigned char UiTestSramHi(void) nonbanked;

void DrawCartTest(void) nonbanked {
    wVramCursor = 0x9820;
    DrawString(TxtCartTest);
    wVramCursor = 0x9860;
    DrawString(TxtRom);
    if (FarCallByte(0, (unsigned int)CheckRomChecksum)) {
        DrawString(TxtRomOk);
    } else {
        DrawString(TxtRomFail);
        wVramCursor = 0x9880;
        DrawString(TxtRomError);
        wVramCursor = 0x98a0;
        DrawString(TxtRomAdvice);
        for (;;) {}
    }
    wVramCursor = 0x9880;
    DrawString(TxtSram);
    if (UiTestSramLo() && UiTestSramHi()) {
        DrawString(TxtSramOk);
    } else {
        DrawString(TxtSramFail);
        wVramCursor = 0x98a0;
        DrawString(TxtSramError);
        wVramCursor = 0x98c0;
        DrawString(TxtSramAdvice);
        for (;;) {}
    }
}
