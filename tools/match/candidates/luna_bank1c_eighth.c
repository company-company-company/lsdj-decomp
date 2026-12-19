/* Bank 1C $59E6-$5AD3: draw compressed-block usage and prompt. */
extern unsigned int FileCalcCompressedSize(void) nonbanked;
extern unsigned char *wTopBarMarkPtr;
extern unsigned char wFileEraseArmed;
extern unsigned char wFilePromptActive, wFilePromptNo;
extern unsigned int wVramCursor;
extern unsigned char wSelectDigitPal, wSelectPal;
extern unsigned char hGameboyType;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette, rVBK;
extern void DrawFileTextField(unsigned char x, unsigned char y,
                              unsigned char width, unsigned char value) nonbanked;
extern void DrawFormat(const char *format, unsigned int value) nonbanked;
extern unsigned int DivU16(unsigned int dividend, unsigned int divisor) nonbanked;
extern void DrawString(const char *text) nonbanked;
extern void CopyToBgTilemap(unsigned char x, unsigned char y,
                            unsigned char width, unsigned char height,
                            const void *src) nonbanked;

unsigned char DrawBlocksUsed(void) nonbanked {
    unsigned int size = FileCalcCompressedSize();
    unsigned int blocks;
    if (*wTopBarMarkPtr != 0x21)
        return 0;
    wFileEraseArmed = 0;
    DrawFileTextField(1, 5, 0x12, 6);
    wFilePromptActive = 1;
    wFilePromptNo = 1;
    wVramCursor = 0x98c2;
    if (size < 120u) {
        DrawFormat((const char *)0x5ad6, size);
    } else {
        blocks = DivU16(size, 0x003c);
        DrawFormat((const char *)0x5ae6, blocks);
    }
    wVramCursor = 0x98e2;
    DrawString((const char *)0x5af4);
    wVramCursor = 0x9926;
    DrawString((const char *)0x5b05);
    wVramCursor = 0x992b;
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    DrawString((const char *)0x5b09);
    if (hGameboyType) {
        rVBK = 1;
        CopyToBgTilemap(0x0b, 9, 2, 1, (const void *)0x5ad4);
        rVBK = 0;
    }
    return 1;
}
