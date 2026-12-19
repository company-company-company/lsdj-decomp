/* Groove selection, editing, clipboard and transport controls. */
extern unsigned char hGameboyType;
extern signed char wGrooveRow;
extern volatile sfr unsigned char hBgDigitPalette;
extern unsigned char wSelectDigitPal;
extern volatile sfr unsigned char hBgPalette;
extern unsigned char wSelectPal;
extern unsigned char wButtons;
extern unsigned char wCursorMode;
extern unsigned char wSelTop;
extern char TxtCancelSelect1D[];
extern unsigned char wAPressEnabled;
extern unsigned char wSelLeft;
extern unsigned char wSelRight;
extern unsigned char wGrooveStepCache[16];
extern unsigned char wGroove;
extern char *wMsgStrPtr;
extern unsigned char wSelBottom;
extern unsigned char wClipboardType;
extern unsigned char wSelectHeld;
extern unsigned char wButtonsSame;
extern unsigned char wBHeld;
extern unsigned char wMapCol;
extern unsigned char wCurrentScreen;
extern char TxtSelect1D[];
extern void RestoreSelectionState(void) nonbanked;
extern void UiDrawTextHw(void) nonbanked;
extern void MapDrawTopRow(void) nonbanked;
extern void StopAllPlayback(void) nonbanked;
extern void StopPlayback(void) nonbanked;
extern void MapMoveUp(void) nonbanked;
extern void RedrawScreen(void) nonbanked;
extern void SaveSelectionState(void) nonbanked;
extern void FarCall(unsigned char bank, void (*function)(void)) nonbanked;
extern void DrawGrooveScreen(void) nonbanked;
extern void GrooveDrawFieldHw(void) nonbanked;
extern void ShowMessage(char *message) nonbanked;
extern unsigned char ReadGrooveStep(unsigned char row) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void WriteGrooveByte(unsigned char row, unsigned char value) nonbanked;
extern void DrawGrooveRow(void) nonbanked;
extern void GrooveDrawField(void) nonbanked;
extern void GrooveRefreshRange(void) nonbanked;
extern void GrooveBuildCache(void) nonbanked;
extern void ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern void GrooveScreen(unsigned char row) nonbanked;
extern void GetScreenScratchCell(unsigned char x, unsigned char y, unsigned char value) nonbanked;
extern void GrooveScreenHw(unsigned char mode) nonbanked;
extern void GrooveRefreshRows(void) nonbanked;

unsigned char DrawGrooveCursor(void) nonbanked {
    unsigned char first, last, value, next;

    value = wGrooveRow + 2;
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    switch (wButtons) {
    case 0x43:
        if (wCursorMode == 4) {
            wGrooveRow = wSelTop;
            FarCall(5, RestoreSelectionState);
            if (hGameboyType) {
                FarCall(1, (void (*)(void))(unsigned int)UiDrawTextHw);
                FarCall(5, MapDrawTopRow);
            }
            DrawGrooveScreen();
            GrooveDrawFieldHw();
            ShowMessage(TxtCancelSelect1D);
        }
        return 1;
    case 0x10:
        if (!wAPressEnabled) break;
        if (!ReadGrooveStep(wGrooveRow)) {
            GetTilemapAddr(2, value);
            DrawHexByte(6);
            WriteGrooveByte(wGrooveRow, 6);
        }
        DrawGrooveRow();
        return 1;
    case 4:
        GrooveDrawField();
        if (wGrooveRow) --wGrooveRow;
        GrooveDrawFieldHw();
        if (wCursorMode == 4) GrooveRefreshRange();
        DrawGrooveRow();
        return 1;
    case 8:
        GrooveDrawField();
        ++wGrooveRow;
        if (wGrooveRow == 16 || !ReadGrooveStep(wGrooveRow - 1)) --wGrooveRow;
        GrooveDrawFieldHw();
        if (wCursorMode == 4) GrooveRefreshRange();
        DrawGrooveRow();
        return 1;
    case 0x11:
        GrooveBuildCache();
        if (wCursorMode == 4 && (!wSelLeft || !wSelRight)) {
            first = wSelTop;
            last = wGrooveRow;
            ComparePtrBytes(&first, &last);
        } else {
            last = wGrooveRow;
            first = wGrooveRow;
        }
        last = (signed char)last + 1;
        for (; first < last; ++first) {
            value = wGrooveStepCache[first];
            if (value < 255) ++value;
            wGrooveStepCache[first] = value;
            GetTilemapAddr(2, first + 2);
            DrawHexByte(value);
        }
        DrawGrooveRow();
        return 1;
    case 0x12:
        GrooveBuildCache();
        if (wCursorMode == 4 && (!wSelLeft || !wSelRight)) {
            first = wSelTop;
            last = wGrooveRow;
            ComparePtrBytes(&first, &last);
        } else {
            last = wGrooveRow;
            first = wGrooveRow;
        }
        last = (signed char)last + 1;
        for (; first < last; ++first) {
            GetTilemapAddr(2, first + 2);
            value = wGrooveStepCache[first];
            if (value > 1) --value;
            wGrooveStepCache[first] = value;
            DrawHexByte(value);
        }
        DrawGrooveRow();
        return 1;
    case 0x14:
    case 0x18:
        GrooveBuildCache();
        if (wCursorMode == 4 && (!wSelLeft || !wSelRight)) {
            first = wSelTop;
            last = wGrooveRow;
            ComparePtrBytes(&first, &last);
        } else {
            last = wGrooveRow;
            first = wGrooveRow;
        }
        first &= 0xfe;
        last = (last & 0xfe) + 2;
        for (; first != last; first += 2) {
            next = wGrooveStepCache[first + 1];
            value = wGrooveStepCache[first];
            if (!next) next = value;
            if (wButtons == 0x14) {
                ++value;
                --next;
            } else {
                --value;
                ++next;
            }
            if (next && value) {
                wGrooveStepCache[first] = value;
                GetTilemapAddr(2, first + 2);
                GrooveScreen(first);
                DrawHexByte(value);
                wGrooveStepCache[first + 1] = next;
                GetTilemapAddr(2, first + 3);
                GrooveScreen(first + 1);
                DrawHexByte(next);
            }
        }
        DrawGrooveRow();
        return 1;
    case 0x21:
        if (wGroove < 31) ++wGroove;
        wMsgStrPtr = 0;
        DrawGrooveScreen();
        return 1;
    case 0x24:
        if (wGroove < 16) wGroove += 16;
        else wGroove = 31;
        wMsgStrPtr = 0;
        DrawGrooveScreen();
        return 1;
    case 0x28:
        if (wGroove & 0x10u) wGroove -= 16;
        else wGroove = 0;
        wMsgStrPtr = 0;
        DrawGrooveScreen();
        return 1;
    case 0x22:
        if (wGroove) --wGroove;
        wMsgStrPtr = 0;
        DrawGrooveScreen();
        return 1;
    case 0x30:
        if (!wAPressEnabled) break;
        wAPressEnabled = 0;
        if (!ReadGrooveStep(wGrooveRow)) break;
        if (!wGrooveRow && !ReadGrooveStep(1)) break;
        GrooveDrawField();
        wCursorMode = 2;
        wSelLeft = 0;
        wSelRight = 1;
        wSelTop = wGrooveRow;
        wSelBottom = wSelTop + 1;
        wClipboardType = 2;
        GetScreenScratchCell(0, wGrooveRow, ReadGrooveStep(wGrooveRow));
        for (first = wGrooveRow; ; ++first) {
            if (first == 15) {
                WriteGrooveByte(first, 0);
                break;
            }
            WriteGrooveByte(first, ReadGrooveStep(first + 1));
        }
        DrawGrooveScreen();
        return 1;
    case 0x50:
        if (wCursorMode == 1 || !wSelectHeld) break;
        if (wCursorMode == 4) {
            wSelectHeld = 0;
            GrooveScreenHw(1);
            break;
        }
        wSelectHeld = 0;
        if (wSelLeft) break;
        GrooveDrawField();
        GrooveRefreshRows();
        return 1;
    case 0xc0:
        if (!wButtonsSame) FarCall(2, (void (*)(void))(unsigned int)StopAllPlayback);
        return 1;
    case 0x80:
        if (wButtonsSame || wBHeld) return 1;
        switch ((signed char)wMapCol) {
        case 0: wCurrentScreen = 4; break;
        case 1: wCurrentScreen = 3; break;
        }
        FarCall(2, (void (*)(void))(unsigned int)StopPlayback);
        wCurrentScreen = 2;
        return 1;
    case 0x44:
        if (wButtonsSame) break;
        FarCall(5, MapMoveUp);
        FarCall(5, (void (*)(void))(unsigned int)RedrawScreen);
        return 1;
    case 0x20:
        if (wCursorMode != 4 || !wAPressEnabled) break;
        GrooveScreenHw(0);
        return 1;
    case 0x60:
        if (!wSelectHeld) break;
        if (wCursorMode == 4 && wClipboardType == 2) {
            first = wSelTop;
            last = wGrooveRow;
            ComparePtrBytes(&first, &last);
            if (first || last != 15) {
                wGrooveRow = 15;
                while (wGrooveRow && !ReadGrooveStep(wGrooveRow)) --wGrooveRow;
                wSelTop = 0;
                wSelectHeld = 0;
                GrooveRefreshRange();
                return 1;
            }
            GrooveScreenHw(0);
            return 1;
        }
        ShowMessage(TxtSelect1D);
        FarCall(5, SaveSelectionState);
        wSelLeft = 0;
        wSelTop = wGrooveRow;
        wSelectHeld = 0;
        return 1;
    }
    return 0;
}
