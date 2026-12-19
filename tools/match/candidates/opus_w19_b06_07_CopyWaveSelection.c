extern unsigned char wClipboardType, wWaveCursor, wWaveSelStart, wWaveSelEnd;
extern unsigned char wSelLeft, wSelRight, wSelTop, wSelBottom, wCursorMode;
extern char TxtCopy[];
extern void DebugTrap(void) nonbanked;
extern void ShowMessage(char *message) nonbanked;
extern void ComparePtrBytes(unsigned char *start, unsigned char *end) nonbanked;
extern unsigned char ChainReadPhraseNote(unsigned char position) nonbanked;
extern void GetScreenScratchCell(unsigned char x, unsigned char y, unsigned char value) nonbanked;
extern void CopySelection(void);
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;

void CopyWaveSelection(void) nonbanked {
    unsigned char i;
    if (wClipboardType != 8)
        DebugTrap();
    ShowMessage(TxtCopy);
    wWaveSelEnd = wWaveCursor;
    wWaveCursor = wWaveSelStart;
    ComparePtrBytes(&wWaveSelStart, &wWaveSelEnd);
    wWaveSelEnd++;
    for (i = 0; i < 32; i += 2) {
        unsigned char pair = ChainReadPhraseNote(i) << 4;
        pair = pair | ChainReadPhraseNote(i + 1);
        GetScreenScratchCell(0, i >> 1, pair);
    }
    GetScreenScratchCell(0, 16, wWaveSelStart);
    GetScreenScratchCell(0, 17, wWaveSelEnd);
    wSelLeft = 0;
    wSelRight = 1;
    wSelTop = 0;
    wSelBottom = 18;
    wCursorMode = 2;
    FarCall(0x1c, (unsigned int)CopySelection);
}
