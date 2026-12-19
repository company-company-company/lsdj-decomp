/* Handle keyboard input and update the name field and cursor. */
extern unsigned char wButtons, wButtonsSame, wAPressEnabled, wNameEditWrapLatch;
extern unsigned char wNameReturnScreen, wNameEditIsInstr, wCurrentScreen;
extern unsigned char wKbdCursorRow, wKbdCursorCol, wKbdLetterPos, wNameEditBuf[];
extern unsigned char hGameboyType, wShadowDigitPal, wShadowPal;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern const unsigned char AlnumChars[][11];
extern void DrawNameEditCursor(unsigned char x, unsigned char last) nonbanked;
extern void CloseNameEditor(void) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawStringIndexed(unsigned char ch) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;
extern void ProjDrawNameField(void) nonbanked;
extern void ProjDrawNameFieldHw(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int fn) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void RedrawScreen(void) nonbanked;

unsigned char NameEditorInput(void) nonbanked {
    signed char ch;
    unsigned char x, last, next, col;
    if (!wButtonsSame)
        wNameEditWrapLatch = 0;
    if (wNameReturnScreen == 13) {
        x = 5;
        last = 7;
    } else {
        x = 10;
        last = wNameEditIsInstr ? 4 : 2;
    }
    switch (wButtons) {
    case 0x10: {
        if (!wAPressEnabled)
            return 0;
        if (wKbdCursorRow == 3) {
            switch (wKbdCursorCol) {
            case 8:
                DrawNameEditCursor(x, last);
                return 1;
            case 9:
                CloseNameEditor();
                return 1;
            }
        }
        ch = AlnumChars[wKbdCursorRow][wKbdCursorCol];
        if ((unsigned int)(wNameEditBuf + 1) <= 0x7fffU)
            DebugTrap();
        wNameEditBuf[wKbdLetterPos] = ch;
        next = wKbdLetterPos + 1;
        wNameEditBuf[next] = 0;
        col = x + wKbdLetterPos;
        GetTilemapAddr(col, 6);
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
        DrawStringIndexed(ch);
        if (wKbdLetterPos != last) {
            DrawTextField(col, 6, 1, hGameboyType ? 3 : 2);
            wKbdLetterPos = next;
            DrawTextField(x + wKbdLetterPos, 6, 1, hGameboyType ? 4 : 1);
        }
        return 1;
    }
    case 0x40:
        DrawNameEditCursor(x, last);
        return 1;
    case 0x80:
        CloseNameEditor();
        return 1;
    case 8:
        ProjDrawNameField();
        if (wKbdCursorRow != 3 && !wNameEditWrapLatch)
            ++wKbdCursorRow;
        else if (!wButtonsSame) {
            wKbdCursorRow = 0;
            wNameEditWrapLatch = 1;
        }
        ProjDrawNameFieldHw();
        return 1;
    case 1:
        ProjDrawNameField();
        if (wKbdCursorCol != 9 && !wNameEditWrapLatch)
            ++wKbdCursorCol;
        else if (!wButtonsSame) {
            wKbdCursorCol = 0;
            wNameEditWrapLatch = 1;
        }
        ProjDrawNameFieldHw();
        return 1;
    case 4:
        ProjDrawNameField();
        if (wKbdCursorRow && !wNameEditWrapLatch)
            --wKbdCursorRow;
        else if (!wButtonsSame) {
            wKbdCursorRow = 3;
            wNameEditWrapLatch = 1;
        }
        ProjDrawNameFieldHw();
        return 1;
    case 2:
        ProjDrawNameField();
        if (wKbdCursorCol && !wNameEditWrapLatch)
            --wKbdCursorCol;
        else if (!wButtonsSame) {
            wKbdCursorCol = 9;
            wNameEditWrapLatch = 1;
        }
        ProjDrawNameFieldHw();
        return 1;
    case 0x20:
        wCurrentScreen = wNameReturnScreen;
        FarCall(3, (unsigned int)RedrawScreen);
        return 1;
    }
    return 0;
}
