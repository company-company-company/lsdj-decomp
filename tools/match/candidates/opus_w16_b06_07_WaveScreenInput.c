extern unsigned char wButtons, wButtonsSame, wBHeld, wAPressEnabled, wSelectHeld;
extern unsigned char wCursorMode, wWaveCursor, wWaveSelStart, wClipboardType;
extern unsigned char wSynth, wSynthScreen;
extern char *wMsgStrPtr, TxtCancelSelect[], TxtSelect[];
extern void RestoreSelectionState(void), SaveSelectionState(void);
extern void MapMoveLeft(void), MapMoveDown(void), RedrawScreen(void);
extern void StopPlayback(void), StopAllPlayback(void);
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*routine)(void)) nonbanked;
extern void DrawWaveScreen(void) nonbanked;
extern void ShowMessage(char *text) nonbanked;
extern void ChainSetCursorSprite(void) nonbanked;
extern void ChainWriteWaveD(unsigned char delta) nonbanked;
extern void ChainWriteWaveB(void) nonbanked;
extern void ChainWriteWaveC(void) nonbanked;
extern void DrawWaveCursor(unsigned char delta) nonbanked;
extern void CopyWaveSelection(void) nonbanked;
extern void ChainReadCursorInput(void) nonbanked;

unsigned char WaveScreenInput(void) nonbanked {
    switch (wButtons) {
    case 0x43:
        if (wCursorMode == 4) {
            wWaveCursor = wWaveSelStart;
            FarCallPointer(5, RestoreSelectionState);
            DrawWaveScreen();
            ShowMessage(TxtCancelSelect);
        }
        return 1;
    case 1:
        if (!wButtonsSame || wWaveCursor != 31) {
            ++wWaveCursor;
            wWaveCursor &= 31;
            ChainSetCursorSprite();
        }
        return 1;
    case 2:
        if (!wButtonsSame || wWaveCursor) {
            --wWaveCursor;
            wWaveCursor &= 31;
            ChainSetCursorSprite();
        }
        return 1;
    case 4: ChainWriteWaveD(1); return 1;
    case 8: ChainWriteWaveD(0xff); return 1;
    case 0x12:
        if (wCursorMode == 4) ChainWriteWaveB();
        else DrawWaveCursor(0xff);
        return 1;
    case 0x11:
        if (wCursorMode == 4) ChainWriteWaveB();
        else DrawWaveCursor(1);
        return 1;
    case 0x14:
    case 0x18:
        ChainWriteWaveC();
        return 1;
    case 0x21:
        ++wSynth;
        wMsgStrPtr = 0;
        DrawWaveScreen();
        return 1;
    case 0x22:
        --wSynth;
        wMsgStrPtr = 0;
        DrawWaveScreen();
        return 1;
    case 0x24:
        wSynth += 16;
        wMsgStrPtr = 0;
        DrawWaveScreen();
        return 1;
    case 0x28:
        wSynth -= 16;
        wMsgStrPtr = 0;
        DrawWaveScreen();
        return 1;
    case 0xc0:
        if (wButtonsSame) return 1;
        FarCall(2, (unsigned int)StopAllPlayback);
        return 1;
    case 0x80:
        if (wButtonsSame || wBHeld) return 1;
        FarCall(2, (unsigned int)StopPlayback);
        return 1;
    case 0x42:
        if (wButtonsSame) return 0;
        if (wSynth < 0xf0) wSynthScreen = wSynth >> 4;
        FarCallPointer(5, MapMoveLeft);
        FarCall(7, (unsigned int)RedrawScreen);
        return 1;
    case 0x48:
        if (wButtonsSame) return 0;
        FarCallPointer(5, MapMoveDown);
        FarCall(7, (unsigned int)RedrawScreen);
        return 1;
    case 0x60:
        if (!wSelectHeld) return 0;
        wSelectHeld = 0;
        switch (wCursorMode) {
        case 1:
        case 2:
            FarCallPointer(5, SaveSelectionState);
            wWaveSelStart = wWaveCursor;
            ShowMessage(TxtSelect);
            break;
        case 4:
            wWaveSelStart = 0;
            wWaveCursor = 31;
            break;
        }
        ChainSetCursorSprite();
        return 1;
    case 0x20:
        if (wCursorMode != 4) return 0;
        if (!wAPressEnabled) return 0;
        CopyWaveSelection();
        ChainSetCursorSprite();
        return 1;
    case 0x50:
        if (wCursorMode != 2) return 0;
        if (wClipboardType != 8) return 0;
        if (!wSelectHeld) return 0;
        wSelectHeld = 0;
        ChainReadCursorInput();
        return 1;
    }
    return 0;
}
