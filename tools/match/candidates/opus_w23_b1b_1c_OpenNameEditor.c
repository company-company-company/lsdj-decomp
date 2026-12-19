extern unsigned char wCurrentScreen, wNameReturnScreen, wNameEditIsInstr, wInstrument;
extern unsigned char wKbdLetterPos, wKbdCursorCol, wKbdCursorRow, wNameEditBuf[];
extern unsigned char wSelectDigitPal, wSelectPal, hGameboyType;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned int wVramCursor;
extern const unsigned char TxtSaveAs[], TxtNameColon[], AlnumChars[];
extern void ClearMarkerSprites(void) nonbanked;
extern void CopyInstrName(unsigned char instrument) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int fn, unsigned char arg) nonbanked;
extern void DrawProjTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char height) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;
extern void DrawString(const unsigned char *text) nonbanked;
extern unsigned int StringLength(const unsigned char *text) nonbanked;
extern void DrawStringIndexed(unsigned char ch) nonbanked;

void OpenNameEditor(void) nonbanked {
    unsigned char field, i, ch;
    /* Reuse the file flag as the cursor row after drawing the name. */
    ClearMarkerSprites();
    wNameReturnScreen = wCurrentScreen;
    if (wNameEditIsInstr)
        FarCallArg(1, (unsigned int)CopyInstrName, wInstrument);
    wKbdLetterPos = 0;
    while (wNameEditBuf[wKbdLetterPos] && wKbdLetterPos != (wNameEditIsInstr ? 4 : 2))
        ++wKbdLetterPos;
    field = wCurrentScreen == 13;
    if (field) {
        DrawProjTextField(4, 4, 12, 9);
        wVramCursor = 0x98a5;
        hBgDigitPalette = 4;
        hBgPalette = 1;
        DrawString(TxtSaveAs);
    } else {
        DrawProjTextField(4, 5, 12, 8);
    }
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    if (field) {
        wVramCursor = 0x98c5;
        DrawString(wNameEditBuf);
        wKbdLetterPos = StringLength(wNameEditBuf);
        if (wKbdLetterPos == 8)
            --wKbdLetterPos;
        wKbdCursorCol = 9;
        wKbdCursorRow = 3;
    } else {
        wVramCursor = 0x98ca;
        for (i = 0; i < (wNameEditIsInstr ? 5 : 3); ++i) {
            ch = wNameEditBuf[i];
            if (!ch)
                ch = ' ';
            DrawStringIndexed(ch);
        }
        hBgDigitPalette = 4;
        hBgPalette = 1;
        wVramCursor = 0x98c5;
        DrawString(TxtNameColon);
    }
    hBgDigitPalette = 4;
    hBgPalette = 1;
    wVramCursor = 0x9905;
    DrawString(AlnumChars);
    wVramCursor = 0x9925;
    DrawString(AlnumChars + 11);
    wVramCursor = 0x9945;
    DrawString(AlnumChars + 22);
    wVramCursor = 0x9965;
    DrawString(AlnumChars + 33);
    if (field) {
        DrawTextField(5, 6, 10, hGameboyType ? 3 : 2);
        DrawTextField(wKbdLetterPos + 5, 6, 1, hGameboyType ? 4 : 1);
    } else {
        DrawTextField(10, 6, wNameEditIsInstr ? 5 : 3, hGameboyType ? 3 : 2);
        DrawTextField(wKbdLetterPos + 10, 6, 1, hGameboyType ? 4 : 1);
    }
    DrawTextField(wKbdCursorCol + 5, (field = wKbdCursorRow + 8), 1, hGameboyType ? 3 : 2);
    wCurrentScreen = 7;
}
