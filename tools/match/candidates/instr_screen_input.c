/* The instrument editor shares a single button dispatch and stack frame.
 * Each type has 18 coordinate slots. Paired kit fields use the adjacent
 * column, so keep the +1 expressions in their switch labels.
 * FarCallFn and FarCallTest are the function-pointer forms of FarCall
 * and FarCallByte. */
extern void FarCallFn(unsigned char bank, void (*fn)(void)) nonbanked;
extern unsigned char FarCallTest(unsigned char bank, void (*fn)(void)) nonbanked;
extern void GetInstrEnv1F(void);
extern void GetInstrByte1F9(void);
extern void GetInstrType1F(void);
extern void GetInstrTable1F2(void);
extern void MapMoveUp(void);
extern void MapMoveDown(void);
extern void MapMoveLeft(void);
extern void MapMoveRight(void);
extern unsigned char wInstrField, wInstrCursorCol, wDefaultNotes, wAHeld;
extern char KitOnA[], KitOffA[], KitOnB[], KitOffB[], KitAll[], KitHalf[];
extern unsigned char KitSelectNext(void) nonbanked;
extern void DrawKitNameField(unsigned char kit) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char field) nonbanked;
extern void WriteCurrentInstrByte(unsigned char field, unsigned char value) nonbanked;
extern void DrawStringIndexed(unsigned char tile) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawFieldValue(unsigned char field, unsigned char value) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawKitDistName(unsigned char value) nonbanked;
extern void InstrField5Prev(void) nonbanked;
extern void SetInstrFlags52(void) nonbanked;
extern void SetInstrTable5(void) nonbanked;

extern char NoiseFree[];
extern unsigned char wButtonsSame;
extern void InstrFieldDecLo(unsigned char field) nonbanked;
extern void SetInstrLen5(void) nonbanked;
extern void GetInstrFlags52(void) nonbanked;
extern void SetInstrByte82(void) nonbanked;
extern unsigned char wButtons, wDrawStep, wInstrument;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;
extern unsigned char MulU8(unsigned char a, unsigned char b) nonbanked;
extern void SetInstrType(unsigned char type) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern unsigned char InstrFieldX[], InstrFieldY[];

extern void DrawPulseDuty(unsigned char duty) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern unsigned char InstrByte9IsZero(void) nonbanked;
extern unsigned int wVramCursor;
extern unsigned char wShadowDigitPal, wShadowPal;
extern sfr unsigned char hBgDigitPalette, hBgPalette;
extern char WavePlayModes[];
extern void DrawInstrByte11(void) nonbanked;
extern void DrawInstrByte10(void) nonbanked;
extern void DrawInstrByte12(void) nonbanked;
extern void DrawInstrRow14(void) nonbanked;
extern void GetInstrLen(void) nonbanked;
extern unsigned char GetInstrByte2(void) nonbanked;
extern unsigned char GetInstrByte10(void) nonbanked;
extern unsigned char GetInstrByte11(void) nonbanked;
extern void SetInstrByte2(unsigned char value) nonbanked;
extern void SetInstrByte10(unsigned char value) nonbanked;
extern void SetInstrByte11(unsigned char value) nonbanked;

extern void DrawInstrumentScreen(void) nonbanked;
extern void GetInstrFlags5(void) nonbanked;
extern void GetInstrType(void) nonbanked;
extern void GetInstrType2(void) nonbanked;
extern void GetInstrType4(void) nonbanked;
extern void InstrAdjustNumber(void) nonbanked;
extern void InstrField5Next(void) nonbanked;
extern void InstrScreenEnter(void) nonbanked;
extern void InstrScreenRefresh(void) nonbanked;
extern void SetInstrByte8(void) nonbanked;
extern void SetInstrFlags53(void) nonbanked;
extern void SetInstrFlags55(void) nonbanked;
extern void SetInstrFlags56(void) nonbanked;
extern void SetInstrLen(void) nonbanked;
extern void SetInstrLen4(void) nonbanked;
extern void SetInstrLen6(void) nonbanked;
extern void SetInstrLen7(void) nonbanked;
extern void SetInstrTable(void) nonbanked;
extern void SetInstrTable2(void) nonbanked;
extern void SetInstrTable3(void) nonbanked;
extern void SetInstrTable4(void) nonbanked;
extern void SetInstrTable6(void) nonbanked;
extern unsigned char wSelectDigitPal, wSelectPal, wAPressEnabled, wInstrEditLatch, wNameEditIsInstr,
    wBHeld, wSelectHeld, wSynth, wSynthScreen, wTable;
extern unsigned char InstrFieldCounts[];
extern unsigned char FarCallByte(unsigned char bank, unsigned int fn) nonbanked;
extern void FarCall(unsigned char bank, unsigned int fn) nonbanked;
extern void FarCallArg(unsigned char bank, void (*fn)(void), unsigned char arg) nonbanked;
extern void WordScreenInput(void), OpenNameEditor(void), DrawInstrFieldHelp(void),
    CopyInstrument(void), PasteInstrument(void);
extern void RedrawScreen(void), StopAllPlayback(void), StopPlayback(void);
extern unsigned char GetInstrByte9(void) nonbanked;
extern unsigned char InstrCheckFieldOption(unsigned char type) nonbanked;
extern unsigned char GetInstrTable(void) nonbanked;
extern void InstrFieldIncLo(unsigned char field) nonbanked;
extern void InstrFieldIncHi(unsigned char field) nonbanked;
extern void InstrFieldDecHi(unsigned char field) nonbanked;
extern unsigned char KitSelectPrev(void) nonbanked;
extern char KitEnableA[], KitLoopA[], KitEnableB[], KitLoopB[], KitFull[], NoiseStep[], KitAllHi[];

unsigned char InstrScreenInput(void) nonbanked {
    unsigned char value, type;
    if (wInstrument == 64)
        return FarCallByte(31, (unsigned int)WordScreenInput);
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    type = ReadCurInstrByte(0);
    if (wAPressEnabled)
        wInstrEditLatch = 0;
    if (wButtons != 0x10)
        wDrawStep = 0;
    if (wButtons & 0x10)
        WriteSongByte(1, (unsigned int)0xa040 + wInstrument, 1);
    switch (wButtons) {
    case 4:
        if (!wInstrField)
            break;
        GetInstrType2();
        --wInstrField;
        switch (type) {
        case 0:
            switch (wInstrField) {
            case 2:
            case 3:
                wInstrField = 1;
                break;
            case 4:
                wInstrField -= 2;
                break;
            case 14:
                --wInstrField;
                break;
            }
            break;
        case 1:
            switch (wInstrField) {
            case 2:
                --wInstrField;
                break;
            case 13:
                --wInstrField; /* fall through */
            case 12:
                switch (GetInstrByte9()) {
                case 1:
                    --wInstrField;
                    break;
                case 0:
                    wInstrField -= 3;
                    break;
                }
                break;
            }
            break;
        case 2:
            if (wInstrField == 16)
                --wInstrField;
            else
                switch ((unsigned char)(wInstrField + wInstrCursorCol - 1)) {
                case 4:
                case 8:
                case 10:
                case 12:
                    --wInstrField;
                    break;
                }
            break;
        case 3:
            switch (wInstrField) {
            case 2:
            case 3:
                wInstrField = 1;
                break;
            case 4:
                wInstrField -= 2;
                break;
            case 11:
                --wInstrField;
                break;
            }
            break;
        }
        GetInstrType();
        return 1;
    case 8:
        GetInstrType2();
        if (InstrFieldCounts[type] - wInstrField - 1) {
            if (type == 1)
                switch (wInstrField) {
                case 1:
                case 2:
                case 12:
                    ++wInstrField;
                    break;
                case 11:
                    if (GetInstrByte9() == 0 || GetInstrByte9() == 1)
                        wInstrField += 2;
                    break;
                case 9:
                    if (InstrByte9IsZero())
                        wInstrField += 4;
                    break;
                }
            ++wInstrField;
            switch (type) {
            case 0:
                switch (wInstrField) {
                case 3:
                case 4:
                    wInstrField = 5;
                    break;
                case 14:
                    ++wInstrField;
                    break;
                }
                break;
            case 2:
                switch (wInstrField) {
                case 5:
                case 8 + 1:
                case 10:
                case 10 + 1:
                case 12:
                case 12 + 1:
                case 16:
                    ++wInstrField;
                    break;
                case 4:
                case 8:
                    if (wInstrCursorCol)
                        ++wInstrField;
                    break;
                }
                break;
            case 3:
                switch (wInstrField) {
                case 3:
                case 4:
                    wInstrField = 5;
                    break;
                case 11:
                    ++wInstrField;
                    break;
                }
                break;
            }
        }
        GetInstrType();
        return 1;
    case 2:
        GetInstrType2();
        switch (type) {
        case 0:
            switch (wInstrField) {
            case 3:
            case 4:
            case 15:
                --wInstrField;
            }
            break;
        case 1:
            switch (wInstrField) {
            case 3:
            case 14:
                --wInstrField;
            }
            break;
        case 2:
            switch (wInstrField) {
            case 5:
            case 8 + 1:
            case 10 + 1:
            case 12 + 1:
            case 17:
                --wInstrField;
                wInstrCursorCol = 0;
            }
            break;
        case 3:
            switch (wInstrField) {
            case 3:
            case 4:
            case 12:
                --wInstrField;
            }
            break;
        }
        GetInstrType();
        return 1;
    case 1:
        GetInstrType2();
        switch (type) {
        case 0:
            switch (wInstrField) {
            case 2:
                if (FarCallTest(31, GetInstrEnv1F))
                    ++wInstrField;
                break;
            case 3:
                if (FarCallTest(31, GetInstrByte1F9))
                    ++wInstrField;
                break;
            case 14:
                ++wInstrField;
                break;
            }
            break;
        case 1:
            switch (wInstrField) {
            case 2:
                ++wInstrField;
                break;
            case 13:
                ++wInstrField;
                break;
            }
            break;
        case 2:
            switch (wInstrField) {
            case 4:
            case 8:
            case 10:
            case 12:
            case 16:
                ++wInstrField;
                wInstrCursorCol = 1;
                break;
            }
            break;
        case 3:
            switch (wInstrField) {
            case 2:
                if (FarCallTest(31, GetInstrEnv1F))
                    ++wInstrField;
                break;
            case 3:
                if (FarCallTest(31, GetInstrByte1F9))
                    ++wInstrField;
                break;
            case 11:
                ++wInstrField;
                break;
            }
            break;
        }
        GetInstrType();
        return 1;

    /* A + Right, fine increment */
    case 0x11: {
        unsigned char rightBase = MulU8(type, 18);
        GetTilemapAddr(((unsigned char *)&InstrFieldX[rightBase])[wInstrField],
                       ((unsigned char *)&InstrFieldY[rightBase])[wInstrField]);
    }
        if (wInstrField == 1) {
            if (type < 3) {
                SetInstrType(type + 1);
            }
            return 1;
        }
        switch (type) {
        case 0: /* Pulse */
            switch (wInstrField) {
            case 2:
                InstrFieldIncLo(1);
                break;
            case 3:
                InstrFieldIncLo(9);
                break;
            case 4:
                InstrFieldIncLo(10);
                break;
            case 5:
                value = ReadCurInstrByte(7);
                if ((value & 0xc0) != 0xc0) {
                    value += 0x40;
                    WriteCurrentInstrByte(7, value);
                    DrawPulseDuty(value >> 6);
                }
                break;
            case 6:
                value = ReadCurInstrByte(7);
                if ((value & 3) == 1)
                    value |= 3;
                else {
                    value &= 0xfc;
                    value |= 2;
                }
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 7:
                SetInstrLen4();
                break;
            case 8:
                value = ReadCurInstrByte(4);
                if (value < 127)
                    ++value;
                WriteCurrentInstrByte(4, value);
                DrawHexByte(value);
                break;
            case 9:
                if (!wButtonsSame)
                    InstrField5Next();
                break;
            case 10:
                GetInstrFlags5();
                break;
            case 13:
                SetInstrByte8();
                break;
            case 11:
                value = ReadCurInstrByte(2);
                WriteCurrentInstrByte(2, ++value);
                DrawHexByte(value);
                break;
            case 12:
                value = ReadCurInstrByte(11) + 1;
                DrawHexByte(value);
                WriteCurrentInstrByte(11, value);
                break;
            case 14:
                SetInstrFlags53();
                break;
            case 15:
                SetInstrTable4();
                break;
            }
            break;
        case 1: /* Wave */
            switch (wInstrField) {
            case 2:
                value = ReadCurInstrByte(1) & 0x60;
                switch (value) {
                case 0:
                    value = 0x60;
                    DrawStringIndexed('1');
                    break;
                case 0x20:
                    DrawStringIndexed('3');
                    break;
                case 0x40:
                    value = 0x20;
                    DrawStringIndexed('3');
                    break;
                case 0x60:
                    value = 0x40;
                    DrawStringIndexed('2');
                    break;
                }
                WriteCurrentInstrByte(1, value);
                break;
            case 3:
                value = ReadCurInstrByte(7);
                if ((value & 3) == 1)
                    value = 3;
                else
                    value = 2;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 4:
                InstrField5Next();
                break;
            case 9:
                value = ReadCurInstrByte(3);
                if (InstrByte9IsZero()) {
                    if (value != 255) {
                        --wVramCursor;
                        DrawHexByte(++value);
                    }
                } else if ((value & 0xf0) != 0xf0) {
                    value += 0x10;
                    DrawByte(value >> 4);
                }
                WriteCurrentInstrByte(3, value);
                break;
            case 8:
                value = ReadCurInstrByte(9);
                if (value != 4) {
                    if (value > 4)
                        value = 0;
                    else
                        ++value;
                    WriteCurrentInstrByte(9, value);
                    DrawString(WavePlayModes + MulU8(value, 9));
                    WriteCurrentInstrByte(3, ReadCurInstrByte(3) & 0xf0);
                    hBgDigitPalette = wShadowDigitPal;
                    hBgPalette = wShadowPal;
                    DrawInstrByte11();
                    DrawInstrByte10();
                    DrawInstrRow14();
                    GetInstrLen();
                }
                break;
            case 11:
                value = GetInstrByte10();
                if (value != 15) {
                    SetInstrByte10(++value);
                    DrawByte(value);

                    hBgDigitPalette = wShadowDigitPal;
                    hBgPalette = wShadowPal;
                    DrawInstrRow14();
                }
                break;
            case 12:
                value = GetInstrByte2();
                if (value & 15u) {
                    SetInstrByte2(--value);
                    DrawInstrRow14();
                }
                break;
            case 10:
                value = GetInstrByte11();
                if (value < 254) {
                    SetInstrByte11(++value);
                    DrawHexByte(value + 1);
                }
                break;
            case 5:
                GetInstrFlags5();
                break;
            case 7:
                SetInstrByte8();
                break;
            case 6:
                value = ReadCurInstrByte(12) + 1;
                if (value != 0x80) {
                    WriteCurrentInstrByte(12, value);
                    DrawInstrByte12();
                }
                break;
            case 13:
                SetInstrFlags53();
                break;
            case 14:
                SetInstrTable4();
                break;
            }
            break;
        case 2: /* Kit */
            switch (wInstrField) {
            case 2:
            case 3:
                DrawKitNameField(KitSelectPrev());
                break;
            case 4:
                value = ReadCurInstrByte(1) & 0x60;
                switch (value) {
                case 0:
                    value = 0x60;
                    DrawStringIndexed('1');
                    break;
                case 0x20:
                    DrawStringIndexed('3');
                    break;
                case 0x40:
                    value = 0x20;
                    DrawStringIndexed('3');
                    break;
                case 0x60:
                    value = 0x40;
                    DrawStringIndexed('2');
                    break;
                }
                WriteCurrentInstrByte(1, value);
                break;
            case 5:
                value = ReadCurInstrByte(7);
                if ((value & 3) == 1)
                    value = 3;
                else
                    value = 2;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 7:
                value = ReadCurInstrByte(8);
                DrawHexByte(++value);
                WriteCurrentInstrByte(8, value);
                break;
            case 12:
                value = ReadCurInstrByte(5);
                if (!(value & 64)) {
                    value |= 64;
                    DrawString(KitEnableA);
                    WriteCurrentInstrByte(5, value);
                } else {
                    value = ReadCurInstrByte(2);
                    value |= 128;
                    DrawString(KitLoopA);
                    WriteCurrentInstrByte(2, value);
                }
                break;
            case 13:
                value = ReadCurInstrByte(5);
                if (!(value & 32)) {
                    value |= 32;
                    DrawString(KitEnableB);
                    WriteCurrentInstrByte(5, value);
                } else {
                    value = ReadCurInstrByte(9);
                    value |= 128;
                    DrawString(KitLoopB);
                    WriteCurrentInstrByte(9, value);
                }
                break;
            case 8:
            case 9:
                value = ReadCurInstrByte(wInstrCursorCol ? 13 : 12);
                if (value < 255)
                    ++value;
                DrawHexByte(value);
                WriteCurrentInstrByte(wInstrCursorCol ? 13 : 12, value);
                break;
            case 10:
            case 11:
                value = ReadCurInstrByte(wInstrCursorCol ? 11 : 3);
                if (value < 255)
                    ++value;
                DrawStringTile20();
                DrawHexByte(value);
                WriteCurrentInstrByte(wInstrCursorCol ? 11 : 3, value);
                break;
            case 14:
                value = ReadCurInstrByte(2) & 0xbf;
                WriteCurrentInstrByte(2, value);
                DrawString(KitFull);
                break;
            case 15:
                value = ReadCurInstrByte(10);
                if (value != 0xd3 || !wDefaultNotes) {
                    WriteCurrentInstrByte(10, ++value);
                    DrawKitDistName(value);
                    wDefaultNotes = 3;
                } else if (wAHeld) {
                    --wDefaultNotes;
                    wAHeld = 0;
                }
                break;
            case 6:
                InstrField5Next();
                break;
            case 16:
                SetInstrFlags53();
                break;
            case 17:
                SetInstrTable4();
                break;
            }
            break;
        case 3: /* Noise */
            switch (wInstrField) {
            case 2:
                InstrFieldIncLo(1);
                break;
            case 3:
                InstrFieldIncLo(9);
                break;
            case 4:
                InstrFieldIncLo(10);
                break;
            case 5:
                value = ReadCurInstrByte(7);
                if ((value & 3) == 1)
                    value = 3;
                else
                    value = 2;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 6:
                SetInstrLen4();
                break;
            case 8:
                if (!wButtonsSame)
                    InstrField5Next();
                break;
            case 7:
                WriteCurrentInstrByte(2, 1);
                DrawString(NoiseStep);
                break;
            case 9:
                GetInstrFlags5();
                break;
            case 10:
                SetInstrByte8();
                break;
            case 11:
                SetInstrFlags53();
                break;
            case 12:
                SetInstrTable4();
                break;
            }
            break;
        }
        return 1;

    /* A + Left, fine decrement */
    case 0x12:
        if (wInstrField == 1) {
            if (type) {
                SetInstrType(type - 1);
            }
            return 1;
        }
        {
            unsigned char leftBase = MulU8(type, 18);
            GetTilemapAddr(((unsigned char *)&InstrFieldX[leftBase])[wInstrField],
                           ((unsigned char *)&InstrFieldY[leftBase])[wInstrField]);
        }
        switch (type) {
        case 0: /* Pulse */
            switch (wInstrField) {
            case 2:
                InstrFieldDecLo(1);
                break;
            case 3:
                InstrFieldDecLo(9);
                break;
            case 4:
                InstrFieldDecLo(10);
                break;
            case 5:
                value = ReadCurInstrByte(7);
                if (value & 0xc0) {
                    value -= 0x40;
                    WriteCurrentInstrByte(7, value);
                    DrawPulseDuty((value & 0xc0) >> 6);
                }
                break;
            case 6:
                value = ReadCurInstrByte(7);
                if ((value & 3) == 2)
                    value |= 3;
                else {
                    value &= 0xfc;
                    value |= 1;
                }
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 7:
                SetInstrLen5();
                break;
            case 8:
                value = ReadCurInstrByte(4);
                if (value)
                    --value;
                WriteCurrentInstrByte(4, value);
                DrawHexByte(value);
                break;
            case 9:
                if (!wButtonsSame)
                    InstrField5Prev();
                break;
            case 10:
                GetInstrFlags52();
                break;
            case 13:
                SetInstrByte82();
                break;
            case 11:
                value = ReadCurInstrByte(2);
                WriteCurrentInstrByte(2, --value);
                DrawHexByte(value);
                break;
            case 12:
                value = ReadCurInstrByte(11) - 1;
                DrawHexByte(value);
                WriteCurrentInstrByte(11, value);
                break;
            case 14:
                SetInstrFlags52();
                break;
            case 15:
                SetInstrTable5();
                break;
            }
            break;
        case 1: /* Wave */
            switch (wInstrField) {
            case 2:
                value = ReadCurInstrByte(1) & 0x60;
                switch (value) {
                case 0:
                    DrawStringIndexed('0');
                    break;
                case 0x20:
                    value = 0x40;
                    DrawStringIndexed('2');
                    break;
                case 0x40:
                    value = 0x60;
                    DrawStringIndexed('1');
                    break;
                case 0x60:
                    value = 0;
                    DrawStringIndexed('0');
                    break;
                }
                WriteCurrentInstrByte(1, value);
                break;
            case 3:
                value = ReadCurInstrByte(7);
                if ((value & 3) == 2)
                    value = 3;
                else
                    value = 1;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 4:
                InstrField5Prev();
                break;
            case 9:
                value = ReadCurInstrByte(3);
                if (InstrByte9IsZero()) {
                    if (value) {
                        --wVramCursor;
                        DrawHexByte(--value);
                    }
                } else if (value & 0xf0) {
                    value -= 0x10;
                    DrawByte(value >> 4);
                }
                WriteCurrentInstrByte(3, value);
                break;
            case 8:
                value = ReadCurInstrByte(9);
                if (value) {
                    if (value > 4)
                        value = 0;
                    else
                        --value;
                    WriteCurrentInstrByte(9, value);
                    DrawString(WavePlayModes + MulU8(value, 9));
                    hBgDigitPalette = wShadowDigitPal;
                    hBgPalette = wShadowPal;
                    DrawInstrByte11();
                    DrawInstrByte10();
                    DrawInstrRow14();
                    GetInstrLen();
                }
                break;
            case 11:
                value = GetInstrByte10();
                if (value & 0x0fu) {
                    SetInstrByte10(--value);
                    DrawByte(value);
                    if (value < GetInstrByte2())
                        SetInstrByte2(value);
                    hBgDigitPalette = wShadowDigitPal;
                    hBgPalette = wShadowPal;
                    DrawInstrRow14();
                }
                break;
            case 12:
                value = GetInstrByte2();
                if (value < GetInstrByte10()) {
                    SetInstrByte2(++value);
                    DrawInstrRow14();
                }
                break;
            case 10:
                value = GetInstrByte11();
                if (value) {
                    SetInstrByte11(--value);
                    DrawHexByte(value + 1);
                }
                break;
            case 5:
                GetInstrFlags52();
                break;
            case 7:
                SetInstrByte82();
                break;
            case 6:
                value = ReadCurInstrByte(12) - 1;
                if (value != 0x7f) {
                    WriteCurrentInstrByte(12, value);
                    DrawInstrByte12();
                }
                break;
            case 13:
                SetInstrFlags52();
                break;
            case 14:
                SetInstrTable5();
                break;
            }
            break;
        case 2: /* Kit */
            switch (wInstrField) {
            case 2:
            case 3: /* InstrParamKit */
                DrawKitNameField(KitSelectNext());
                break;
            case 4: /* InstrParamByte1Hi */
                value = ReadCurInstrByte(1) & 0x60;
                switch (value) {
                case 0:
                    DrawStringIndexed('0');
                    break;
                case 0x20:
                    value = 0x40;
                    DrawStringIndexed('2');
                    break;
                case 0x40:
                    value = 0x60;
                    DrawStringIndexed('1');
                    break;
                case 0x60:
                    value = 0;
                    DrawStringIndexed('0');
                    break;
                }
                WriteCurrentInstrByte(1, value);
                break;
            case 5: /* InstrParamByte7Lo */
                value = ReadCurInstrByte(7);
                if ((value & 3) == 2)
                    value = 3;
                else
                    value = 1;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 7: /* InstrParamByte8 */
                value = ReadCurInstrByte(8);
                DrawHexByte(--value);
                WriteCurrentInstrByte(8, value);
                break;
            case 12: /* InstrParamByte2Lo7 */
                value = ReadCurInstrByte(2);
                if ((signed char)value & 0x80) {
                    value &= 0x7f;
                    DrawString(KitOnA);
                    WriteCurrentInstrByte(2, value);
                } else {
                    value = ReadCurInstrByte(5);
                    value = (signed char)value & (int)0xbf;
                    DrawString(KitOffA);
                    WriteCurrentInstrByte(5, value);
                }
                break;
            case 13: /* InstrParamByte9Lo7 */
                value = ReadCurInstrByte(9);
                if ((signed char)value & 0x80) {
                    value &= 0x7f;
                    DrawString(KitOnB);
                    WriteCurrentInstrByte(9, value);
                } else {
                    value = ReadCurInstrByte(5);
                    value = (signed char)value & (int)0xdf;
                    DrawString(KitOffB);
                    WriteCurrentInstrByte(5, value);
                }
                break;
            case 8:
            case 9: /* InstrParamColA */
                value = ReadCurInstrByte(wInstrCursorCol ? 13 : 12);
                if (value)
                    --value;
                DrawHexByte(value);
                WriteCurrentInstrByte(wInstrCursorCol ? 13 : 12, value);
                break;
            case 10:
            case 11: /* InstrParamColB */
                value = ReadCurInstrByte(wInstrCursorCol ? 11 : 3);
                if (value)
                    --value;
                if (value) {
                    DrawStringTile20();
                    DrawHexByte(value);
                } else {
                    DrawString(KitAll);
                }
                WriteCurrentInstrByte(wInstrCursorCol ? 11 : 3, value);
                break;
            case 14: /* InstrParamByte2Alt */
                value = ReadCurInstrByte(2) | 0x40;
                WriteCurrentInstrByte(2, value);
                DrawString(KitHalf);
                break;
            case 15: /* InstrParamByte10 */
                value = ReadCurInstrByte(10);
                if (value != 0xd0 || !wDefaultNotes) {
                    WriteCurrentInstrByte(10, --value);
                    DrawKitDistName(value);
                    wDefaultNotes = 3;
                } else if (wAHeld) {
                    --wDefaultNotes;
                    wAHeld = 0;
                }
                break;
            case 6:
                InstrField5Prev();
                break;
            case 16:
                SetInstrFlags52();
                break;
            case 17:
                SetInstrTable5();
                break;
            }
            break;
        case 3: /* Noise */
            switch (wInstrField) {
            case 2:
                InstrFieldDecLo(1);
                break;
            case 3:
                InstrFieldDecLo(9);
                break;
            case 4:
                InstrFieldDecLo(10);
                break;
            case 5:
                value = ReadCurInstrByte(7);
                if ((value & 3) == 2)
                    value = 3;
                else
                    value = 1;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, value);
                break;
            case 6:
                SetInstrLen5();
                break;
            case 8:
                if (!wButtonsSame)
                    InstrField5Prev();
                break;
            case 7:
                WriteCurrentInstrByte(2, 0);
                DrawString(NoiseFree);
                break;
            case 9:
                GetInstrFlags52();
                break;
            case 10:
                SetInstrByte82();
                break;
            case 11:
                SetInstrFlags52();
                break;
            case 12:
                SetInstrTable5();
                break;
            }
            break;
        }
        return 1;

    /* A + Up, coarse increment */
    case 0x14: {
        unsigned char upBase = MulU8(type, 18);
        GetTilemapAddr(((unsigned char *)&InstrFieldX[upBase])[wInstrField],
                       ((unsigned char *)&InstrFieldY[upBase])[wInstrField]);
    }
        switch (type) {
        case 0:
            switch (wInstrField) {
            case 2:
                InstrFieldIncHi(1);
                break;
            case 3:
                InstrFieldIncHi(9);
                break;
            case 4:
                InstrFieldIncHi(10);
                break;
            case 5:
                value = ReadCurInstrByte(7);
                if ((value & 0xc0) != 0xc0) {
                    value += 64;
                    WriteCurrentInstrByte(7, value);
                    DrawPulseDuty(value >> 6);
                }
                break;
            case 6:
                value = ReadCurInstrByte(7);
                value |= 3;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, 3);
                break;
            case 7:
                SetInstrLen6();
                break;
            case 8:
                value = ReadCurInstrByte(4);
                if ((value & 0x70) != 0x70)
                    value += 16;
                WriteCurrentInstrByte(4, value);
                DrawHexByte(value);
                break;
            case 9:
                SetInstrFlags56();
                break;
            case 11:
                value = ReadCurInstrByte(2);
                value += 12;
                DrawHexByte(value);
                WriteCurrentInstrByte(2, value);
                break;
            case 12:
                value = ReadCurInstrByte(11) + 16;
                WriteCurrentInstrByte(11, value);
                DrawHexByte(value);
                break;
            case 14:
                SetInstrFlags53();
                wVramCursor -= 7;
                SetInstrFlags53();
                break;
            case 15:
                SetInstrTable2();
                break;
            }
            break;
        case 1:
            switch (wInstrField) {
            case 2:
                DrawStringIndexed('3');
                WriteCurrentInstrByte(1, 32);
                break;
            case 3:
                WriteCurrentInstrByte(7, 3);
                DrawFieldValue(12, 3);
                break;
            case 4:
                SetInstrFlags56();
                break;

            case 10:
                value = GetInstrByte11();
                if (value < 239) {
                    value += 16;
                    SetInstrByte11(value);
                    DrawHexByte(value + 1);
                }
                break;
            case 9:
                if (InstrByte9IsZero()) {
                    value = ReadCurInstrByte(3);
                    if (value < 240) {
                        --wVramCursor;
                        value += 16;
                        DrawHexByte(value);
                        WriteCurrentInstrByte(3, value);
                    }
                }
                break;
            case 11:
                value = 15 - GetInstrByte10();
                SetInstrByte10(15);
                DrawStringIndexed('F');
                value = GetInstrByte2() + value;
                if (value & 0xf0)
                    value = 15;
                SetInstrByte2(value);
                hBgDigitPalette = wShadowDigitPal;
                hBgPalette = wShadowPal;
                DrawInstrRow14();
                break;
            case 12:
                SetInstrByte2(0);
                DrawInstrRow14();
                break;

            case 6:
                value = ReadCurInstrByte(12) + 16;
                if ((value & 0xf0) == 128)
                    value = 127;
                WriteCurrentInstrByte(12, value);
                DrawInstrByte12();
                break;
            case 13:
                SetInstrFlags53();
                wVramCursor -= 7;
                SetInstrFlags53();
                break;
            case 14:
                SetInstrTable2();
                break;
            }
            break;
        case 2:
            switch (wInstrField) {
            case 2:
            case 3: {
                unsigned char kit;
                for (value = 16; value; --value)
                    kit = KitSelectPrev();
                DrawKitNameField(kit);
            } break;
            case 4:
                DrawStringIndexed('3');
                WriteCurrentInstrByte(1, 32);
                break;
            case 5:
                WriteCurrentInstrByte(7, 3);
                DrawFieldValue(12, 3);
                break;
            case 7:
                value = ReadCurInstrByte(8) + 16;
                DrawHexByte(value);
                WriteCurrentInstrByte(8, value);
                break;
            case 8:
            case 8 + 1:
                value = ReadCurInstrByte(wInstrCursorCol ? 13 : 12);
                if ((value & 0xf0) != 0xf0)
                    value += 16;
                else
                    value = 255;
                DrawHexByte(value);
                WriteCurrentInstrByte(wInstrCursorCol ? 13 : 12, value);
                break;
            case 10:
            case 10 + 1:
                value = ReadCurInstrByte(wInstrCursorCol ? 11 : 3);
                if ((value & 0xf0) != 0xf0)
                    value += 16;
                else
                    value = 255;
                DrawStringTile20();
                DrawHexByte(value);
                WriteCurrentInstrByte(wInstrCursorCol ? 11 : 3, value);
                break;
            case 15:
                value = ReadCurInstrByte(10);
                if (value != 211 || !wDefaultNotes) {
                    if (value > 194 && value < 211)
                        value = 211;
                    else
                        value += 16;
                    WriteCurrentInstrByte(10, value);
                    DrawKitDistName(value);
                    wDefaultNotes = 3;
                } else if (wAHeld) {
                    --wDefaultNotes;
                    wAHeld = 0;
                }
                break;
            case 6:
                SetInstrFlags56();
                break;
            case 16:
                SetInstrFlags53();
                wVramCursor -= 7;
                SetInstrFlags53();
                break;
            case 17:
                SetInstrTable2();
                break;
            }
            break;
        case 3:
            switch (wInstrField) {
            case 2:
                InstrFieldIncHi(1);
                break;
            case 3:
                InstrFieldIncHi(9);
                break;
            case 4:
                InstrFieldIncHi(10);
                break;
            case 5:
                WriteCurrentInstrByte(7, 3);
                DrawFieldValue(12, 3);
                break;
            case 6:
                SetInstrLen6();
                break;
            case 11:
                SetInstrFlags53();
                wVramCursor -= 7;
                SetInstrFlags53();
                break;
            case 12:
                SetInstrTable2();
                break;
            }
            break;
        }
        return 1;

    /* A + Down, coarse decrement */
    case 0x18: {
        unsigned char downBase = MulU8(type, 18);
        GetTilemapAddr(((unsigned char *)&InstrFieldX[downBase])[wInstrField],
                       ((unsigned char *)&InstrFieldY[downBase])[wInstrField]);
    }
        switch (type) {
        case 0:
            switch (wInstrField) {
            case 2:
                InstrFieldDecHi(1);
                break;
            case 3:
                InstrFieldDecHi(9);
                break;
            case 4:
                InstrFieldDecHi(10);
                break;
            case 5:
                value = ReadCurInstrByte(7);
                if (value & 0xc0) {
                    value -= 64;
                    WriteCurrentInstrByte(7, value);
                    DrawPulseDuty((value & 0xc0) >> 6);
                }
                break;
            case 6:
                value = ReadCurInstrByte(7) & 0xfc;
                WriteCurrentInstrByte(7, value);
                DrawFieldValue(12, 0);
                break;
            case 7:
                SetInstrLen7();
                break;
            case 8:
                value = ReadCurInstrByte(4);
                if (value & 0xf0)
                    value -= 16;
                WriteCurrentInstrByte(4, value);
                DrawHexByte(value);
                break;
            case 9:
                SetInstrFlags55();
                break;
            case 11:
                value = ReadCurInstrByte(2);
                value -= 12;
                WriteCurrentInstrByte(2, value);
                DrawHexByte(value);
                break;
            case 12:
                value = ReadCurInstrByte(11) - 16;
                DrawHexByte(value);
                WriteCurrentInstrByte(11, value);
                break;
            case 14:
                SetInstrFlags52();
                wVramCursor -= 7;
                SetInstrFlags52();
                break;
            case 15:
                SetInstrTable6();
                break;
            }
            break;
        case 1:
            switch (wInstrField) {
            case 2:
                DrawStringIndexed('0');
                WriteCurrentInstrByte(1, 0);
                break;
            case 3:
                WriteCurrentInstrByte(7, 0);
                DrawFieldValue(12, 0);
                break;
            case 4:
                SetInstrFlags55();
                break;
            case 11:
                SetInstrByte10(0);
                DrawStringIndexed('0');
                hBgDigitPalette = wShadowDigitPal;
                hBgPalette = wShadowPal; /* fall through */
            case 12:
                SetInstrByte2(GetInstrByte10());
                DrawInstrRow14();
                break;
            case 10:
                value = GetInstrByte11();
                if (value < 16)
                    value = 0;
                else
                    value -= 16;
                SetInstrByte11(value);
                DrawHexByte(value + 1);
                break;
            case 9:
                if (InstrByte9IsZero()) {
                    value = ReadCurInstrByte(3);
                    if (value >= 16) {
                        --wVramCursor;
                        value -= 16;
                        DrawHexByte(value);
                        WriteCurrentInstrByte(3, value);
                    }
                }
                break;

            case 6:
                value = ReadCurInstrByte(12) - 16;
                if ((value & 0xf0) == 112)
                    value = 128;
                WriteCurrentInstrByte(12, value);
                DrawInstrByte12();
                break;
            case 13:
                SetInstrFlags52();
                wVramCursor -= 7;
                SetInstrFlags52();
                break;
            case 14:
                SetInstrTable6();
                break;
            }
            break;
        case 2:
            switch (wInstrField) {
            case 2:
            case 3: {
                unsigned char kit;
                for (value = 16; value; --value)
                    kit = KitSelectNext();
                DrawKitNameField(kit);
            } break;
            case 4:
                DrawStringIndexed('0');
                WriteCurrentInstrByte(1, 0);
                break;
            case 5:
                WriteCurrentInstrByte(7, 0);
                DrawFieldValue(12, 0);
                break;
            case 7:
                value = ReadCurInstrByte(8) - 16;
                DrawHexByte(value);
                WriteCurrentInstrByte(8, value);
                break;
            case 8:
            case 8 + 1:
                value = ReadCurInstrByte(wInstrCursorCol ? 13 : 12);
                if (value & 0xf0)
                    value -= 16;
                else
                    value = 0;
                DrawHexByte(value);
                WriteCurrentInstrByte(wInstrCursorCol ? 13 : 12, value);
                break;
            case 10:
            case 10 + 1:
                value = ReadCurInstrByte(wInstrCursorCol ? 11 : 3);
                if (value & 0xf0)
                    value -= 16;
                else
                    value = 0;
                if (value) {
                    DrawStringTile20();
                    DrawHexByte(value);
                } else
                    DrawString(KitAllHi);
                WriteCurrentInstrByte(wInstrCursorCol ? 11 : 3, value);
                break;
            case 15:
                value = ReadCurInstrByte(10);
                if (value != 208 || !wDefaultNotes) {
                    if (value > 208 && value < 224)
                        value = 208;
                    else
                        value -= 16;
                    WriteCurrentInstrByte(10, value);
                    DrawKitDistName(value);
                    wDefaultNotes = 3;
                } else if (wAHeld) {
                    --wDefaultNotes;
                    wAHeld = 0;
                }
                break;
            case 6:
                SetInstrFlags55();
                break;
            case 16:
                SetInstrFlags52();
                wVramCursor -= 7;
                SetInstrFlags52();
                break;
            case 17:
                SetInstrTable6();
                break;
            }
            break;
        case 3:
            switch (wInstrField) {
            case 2:
                InstrFieldDecHi(1);
                break;
            case 3:
                InstrFieldDecHi(9);
                break;
            case 4:
                InstrFieldDecHi(10);
                break;
            case 5:
                WriteCurrentInstrByte(7, 0);
                DrawFieldValue(12, 0);
                break;
            case 6:
                SetInstrLen7();
                break;
            case 11:
                SetInstrFlags52();
                wVramCursor -= 7;
                SetInstrFlags52();
                break;
            case 12:
                SetInstrTable6();
                break;
            }
            break;
        }
        return 1;

    /* A alone, edit the name or show field help */
    case 0x10:
        if (wAPressEnabled) {
            if (!wInstrField) {
                wNameEditIsInstr = 1;
                FarCall(27, (unsigned int)OpenNameEditor);
            } else if (wDrawStep++ == 1) {
                if (InstrCheckFieldOption(type)) {
                    {
                        unsigned char optionBase = MulU8(type, 18);
                        GetTilemapAddr(((unsigned char *)&InstrFieldX[optionBase])[wInstrField],
                                       ((unsigned char *)&InstrFieldY[optionBase])[wInstrField]);
                    }

                    SetInstrTable3();
                } else if (type == 1 && wInstrField == 9 && !InstrByte9IsZero()) {
                    SetInstrLen();
                    return 1;
                }
                FarCallArg(5, DrawInstrFieldHelp, type);
            } else if (wDrawStep == 1 && InstrCheckFieldOption(type) && !GetInstrTable()) {
                SetInstrTable();
                {
                    value = MulU8(type, 18);
                    GetTilemapAddr(((unsigned char *)&InstrFieldX[value])[wInstrField - 1],
                                   ((unsigned char *)&InstrFieldY[value])[wInstrField - 1]);
                }
                hBgDigitPalette = wShadowDigitPal;
                hBgPalette = wShadowPal;
                FarCallFn(31, GetInstrType1F);
                ++wVramCursor;
                hBgDigitPalette = wSelectDigitPal;
                hBgPalette = wSelectPal;
                FarCallFn(31, GetInstrTable1F2);
            }
        }
        return 1;

    /* B + direction, change instrument */
    case 0x21:
        InstrScreenEnter();
        return 1;
    case 0x22:
        InstrScreenRefresh();
        return 1;
    case 0x24:
        wInstrument += 15;
        if (wInstrument > 64)
            wInstrument = 64;
        InstrScreenEnter();
        return 1;
    case 0x28:
        InstrAdjustNumber();
        return 1;

    /* Select + direction, move between screens */
    case 0x44:
        if (!wButtonsSame) {
            if (type == 1) {
                wSynth = ReadCurInstrByte(3);
                wSynthScreen = wSynth >> 4;
            }
            FarCallFn(5, MapMoveUp);
            FarCall(4, (unsigned int)RedrawScreen);
        }
        break;
    case 0x48:
        if (!wButtonsSame) {
            FarCallFn(5, MapMoveDown);
            FarCall(4, (unsigned int)RedrawScreen);
        }
        break;
    case 0x42:
        if (!wButtonsSame) {
            FarCallFn(5, MapMoveLeft);
            FarCall(4, (unsigned int)RedrawScreen);
            return 1;
        }
        break;
    case 0x41:
        if (!wButtonsSame) {
            FarCallFn(5, MapMoveRight);
            value = ReadCurInstrByte(6);
            if (value & 32)
                wTable = value & 31;
            FarCall(4, (unsigned int)RedrawScreen);
            return 1;
        }
        break;

    /* Select + A, paste or finish editing */
    case 0x50:
        if (!wSelectHeld)
            return 0;
        if (wInstrEditLatch)
            GetInstrType4();
        else
            FarCall(1, (unsigned int)PasteInstrument);
        DrawInstrumentScreen();
        wSelectHeld = 0;
        return 1;
    case 0x70:
        wSelectHeld = 0;
        if (wInstrEditLatch) {
            GetInstrType4();
            DrawInstrumentScreen();
        }
        return 1;
    case 0xc0:
        if (wButtonsSame)
            return 1;
        FarCall(2, (unsigned int)StopAllPlayback);
        return 1;
    case 0x80:
        if (wButtonsSame || wBHeld)
            return 1;
        FarCall(2, (unsigned int)StopPlayback);
        return 1;
    case 0x60:
        if (!wSelectHeld)
            return 1;
        wSelectHeld = 0;
        FarCall(1, (unsigned int)CopyInstrument);
        wInstrEditLatch = 1;
        return 1;
    }
    return 0;
}
