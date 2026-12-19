/* Choose a minute or hour count for the unsaved-work prompt. */
extern unsigned char *wTopBarMarkPtr;
extern unsigned char wFileEraseArmed, wFilePromptActive, wFilePromptNo;
extern unsigned char wSelectDigitPal, wSelectPal;
extern unsigned char hGameboyType;
extern unsigned int wVramCursor;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette, rVBK;
extern const char TxtLoseMinutes[], TxtLoseMin[], TxtLoseHours[];
extern const char TxtOfUnsaved[], TxtYes1C[], TxtNo1C[];
extern unsigned int DivU16(unsigned int a, unsigned int b) nonbanked;
extern unsigned int FileCalcCompressedSize(void) nonbanked;
extern void DrawFileTextField(unsigned char x, unsigned char y,
                              unsigned char width, unsigned char value) nonbanked;
extern void DrawFormat(const char *format, unsigned int value) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void CopyToBgTilemap(unsigned char x, unsigned char y,
                            unsigned char width, unsigned char height,
                            const void *src) nonbanked;

unsigned char DrawBlocksUsed(void) nonbanked {
    unsigned int minutes = FileCalcCompressedSize();
    if (*wTopBarMarkPtr != '!')
        return 0;
    wFileEraseArmed = 0;
    DrawFileTextField(1, 5, 0x12, 6);
    wFilePromptActive = 1;
    wFilePromptNo = 1;
    wVramCursor = 0x98c2;
    if (minutes <= 119u)
        DrawFormat(TxtLoseMin, minutes);
    else
        DrawFormat(TxtLoseHours, DivU16(minutes, 60));
    wVramCursor = 0x98e2;
    DrawString(TxtOfUnsaved);
    wVramCursor = 0x9926;
    DrawString(TxtYes1C);
    wVramCursor = 0x992b;
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    DrawString(TxtNo1C);
    if (hGameboyType) {
        rVBK = 1;
        CopyToBgTilemap(0x0b, 9, 2, 1, TxtLoseMinutes);
        rVBK = 0;
    }
    return 1;
}
