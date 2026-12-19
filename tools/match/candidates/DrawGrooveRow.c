extern unsigned char wGrooveCacheValid;
extern unsigned char wGrooveStepCache[16];
extern char TxtPctD1D[];
extern void DrawFormat(char *format, unsigned int value) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char ReadGrooveStep(unsigned char step) nonbanked;

void DrawGrooveRow(void) nonbanked {
    unsigned char step;
    unsigned int first;
    unsigned int second;
    unsigned char percent;

    for (step = 0; step != 0x10; step += 2) {
        if (wGrooveCacheValid) {
            first = wGrooveStepCache[step];
            second = wGrooveStepCache[step + 1];
        } else {
            first = ReadGrooveStep(step);
            second = ReadGrooveStep(step + 1);
        }
        if (second) {
            GetTilemapAddr(5, step + 2);
            if (step & 2) {
                hBgDigitPalette = 4;
                hBgPalette = 1;
            } else {
                hBgDigitPalette = wShadowDigitPal;
                hBgPalette = wShadowPal;
            }
            percent = first * 100 / (first + second);
            DrawFormat(TxtPctD1D, percent);
            DrawStringIndexed(0x25);
            if (percent < 10) DrawStringTile20();
        }
    }
}
