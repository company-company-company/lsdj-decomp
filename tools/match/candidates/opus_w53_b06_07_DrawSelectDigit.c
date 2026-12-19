/* FarCallMap is FarCall with a function pointer argument. The sample
 * index shares the low byte of wWordClipPtr. */
/* Speech editor input. The two columns select an allophone and its length. */
typedef unsigned char byte;
extern volatile sfr byte hBgDigitPalette, hBgPalette;
extern byte wSelectDigitPal, wSelectPal, wShadowDigitPal, wShadowPal;
extern byte wWordEditRow, wWordEditCol, wSpeechCursorRow;
extern byte wButtons, wButtonsSame, wBHeld, wAPressEnabled;
extern byte wClipboardType, wCursorMode, wWordClipCell0[], wClipboardBuf[];
/* The speech editor reuses the low byte of its clipboard pointer as the sample index. */
extern byte *wWordClipPtr;
extern byte wWordSample;
extern char wSampleNoteString[];
extern void DrawString(char *text) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawHexByte(byte value) nonbanked;
extern void GetTilemapAddr(byte x, byte y) nonbanked;
extern byte ModU8(byte value, byte divisor) nonbanked;
extern byte ChainScaleValue(byte value) nonbanked;
extern void ReadKitSampleName(byte note, byte sample) nonbanked;
extern void ChainDrawWaveCellHw(void) nonbanked;
extern void ChainDrawWaveCell(void) nonbanked;
extern void DrawWaveCellPair(void) nonbanked;
extern void DrawWordScreen(void) nonbanked;
extern void DrawSampleNameCell(byte value) nonbanked;
extern void DebugTrap(void) nonbanked;
extern byte AccessWord(void) nonbanked;
extern void WriteWordCell(byte value) nonbanked;
extern void FarCall(byte bank, unsigned int address) nonbanked;
extern void FarCallMap(byte bank, void (*move)(void)) nonbanked;
extern void MapMoveLeft(void), MapMoveUp(void), MapMoveDown(void);
extern void RedrawScreen(void), StopAllPlayback(void), StopPlayback(void);

byte DrawSelectDigit(void) nonbanked {
    volatile byte value, saved, y;
    byte length;
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    y = wWordEditRow + 2;
    GetTilemapAddr(wWordEditCol * 4 + 2, y);
    switch (wButtons) {
    case 4:
        if (wWordEditRow) {
            ChainDrawWaveCell();
            --wWordEditRow;
            ChainDrawWaveCellHw();
        }
        return 1;
    case 8:
        DrawWaveCellPair();
        return 1;
    case 2:
        ChainDrawWaveCell();
        wWordEditCol = 0;
        ChainDrawWaveCellHw();
        return 1;
    case 1:
        ChainDrawWaveCell();
        wWordEditCol = 1;
        ChainDrawWaveCellHw();
        return 1;
    case 0x30:
        if (!wAPressEnabled) return 0;
        value = wWordEditCol;
        if (wClipboardType != 12 && wCursorMode == 4) DebugTrap();
        wClipboardType = 12;
        wCursorMode = 2;
        wWordEditCol = 0;
        wWordClipCell0[0] = AccessWord();
        wClipboardBuf[0] = AccessWord();
        wWordEditCol = 1;
        wWordClipPtr = wWordClipCell0 + 1;
        length = AccessWord();
        *wWordClipPtr = length;
        wWordClipPtr = wClipboardBuf + 1;
        length = AccessWord();
        *wWordClipPtr = length;
        WriteWordCell(0);
        wWordEditCol = 0;
        WriteWordCell(0);
        wWordEditCol = value;
        DrawWordScreen();
        return 1;
    case 0x50:
        if (wClipboardType != 12) return 0;
        value = wWordEditCol;
        wWordEditCol = 0;
        length = wClipboardBuf[0];
        WriteWordCell(length);
        wWordEditCol = 1;
        length = wClipboardBuf[1];
        WriteWordCell(length);
        wWordEditCol = value;
        DrawWordScreen();
        DrawWaveCellPair();
        return 1;
    case 0x10:
        if (!wAPressEnabled) return 0;
        saved = wWordEditCol;
        if (!wWordEditCol) {
            if (!AccessWord()) {
                byte sample = wWordClipCell0[0];
                if (sample) {
                    WriteWordCell(sample);
                    wWordEditCol = 1;
                    length = wWordClipCell0[1];
                    WriteWordCell(length);
                    GetTilemapAddr(2, y);
                    hBgDigitPalette = 4;
                    hBgPalette = 1;
                    value = sample;
                    --value;
                    wWordSample = ModU8(value, 15) + 1;
                    ReadKitSampleName(ChainScaleValue(value), wWordSample);
                    DrawString(wSampleNoteString);
                    DrawStringTile20();
                    hBgDigitPalette = wShadowDigitPal;
                    hBgPalette = wShadowPal;
                    DrawHexByte(length);
                    wWordEditCol = saved;
                    ChainDrawWaveCellHw();
                    return 1;
                }
            }
            wWordEditCol = saved;
        } else if (!AccessWord()) {
            length = wWordClipCell0[1];
            WriteWordCell(length);
            GetTilemapAddr(6, y);
            hBgDigitPalette = wSelectDigitPal;
            hBgPalette = wSelectPal;
            DrawHexByte(length);
            return 1;
        }
        return 0;
    case 0x11:
        value = AccessWord();
        if (wWordEditCol) {
            if (value < 255) ++value;
            DrawHexByte(value);
            wWordClipCell0[1] = value;
        } else if (value != 59) {
            ReadKitSampleName(ChainScaleValue(value), ModU8(value, 15) + 1);
            ++value;
            wWordClipCell0[0] = value;
            DrawString(wSampleNoteString);
        }
        WriteWordCell(value);
        return 1;
    case 0x12:
        value = AccessWord();
        if (wWordEditCol) {
            if (value) --value;
            DrawHexByte(value);
            wWordClipCell0[1] = value;
        } else if (value > 1) {
            value -= 2;
            ReadKitSampleName(ChainScaleValue(value), ModU8(value, 15) + 1);
            ++value;
            wWordClipCell0[0] = value;
            DrawString(wSampleNoteString);
        }
        WriteWordCell(value);
        return 1;
    case 0x14:
        value = AccessWord() + 16;
        if (wWordEditCol) {
            if (value < 16) return 0;
            DrawHexByte(value);
            wWordClipCell0[1] = value;
        } else {
            if (value > 59) value = 59;
            DrawSampleNameCell(value);
        }
        WriteWordCell(value);
        return 1;
    case 0x18:
        value = AccessWord() - 16;
        if (wWordEditCol) {
            if (value >= 240) return 0;
            DrawHexByte(value);
            wWordClipCell0[1] = value;
        } else {
            if (value > 128) value = 1;
            DrawSampleNameCell(value);
        }
        WriteWordCell(value);
        return 1;
    case 0x22:
        if (wSpeechCursorRow) {
            --wSpeechCursorRow;
            DrawWordScreen();
        }
        return 1;
    case 0x21:
        if ((unsigned int)wSpeechCursorRow <= 12u) {
            ++wSpeechCursorRow;
            DrawWordScreen();
        }
        return 1;
    case 0x28:
        wSpeechCursorRow -= 12;
        if (wSpeechCursorRow > 128) wSpeechCursorRow = 0;
        DrawWordScreen();
        return 1;
    case 0x24:
        wSpeechCursorRow += 12;
        if (wSpeechCursorRow >= 14) wSpeechCursorRow = 13;
        DrawWordScreen();
        return 1;
    case 0x42:
        if (!wButtonsSame) {
            FarCallMap(5, MapMoveLeft);
            FarCall(4, (unsigned int)RedrawScreen);
            return 1;
        }
        break;
    case 0x44:
        if (!wButtonsSame) {
            FarCallMap(5, MapMoveUp);
            FarCall(4, (unsigned int)RedrawScreen);
            return 1;
        }
        break;
    case 0x48:
        if (!wButtonsSame) {
            FarCallMap(5, MapMoveDown);
            FarCall(4, (unsigned int)RedrawScreen);
            return 1;
        }
        break;
    case 0xc0:
        if (wButtonsSame) return 1;
        FarCall(2, (unsigned int)StopAllPlayback);
        return 1;
    case 0x80:
        if (wButtonsSame || wBHeld) return 1;
        FarCall(2, (unsigned int)StopPlayback);
        return 1;
    }
    return 0;
}
