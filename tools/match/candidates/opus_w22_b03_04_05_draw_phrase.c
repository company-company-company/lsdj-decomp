extern unsigned char wPhrase;
extern unsigned char wPhraseDrawMode;
extern unsigned char wPhraseCol;
extern signed char wPhraseRow;
extern unsigned char wCursorMode;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char hGameboyType;
extern unsigned char wSongReadBuf[];
extern unsigned char wUsedTableMap[];
extern unsigned char wKitBankA[];
extern unsigned char wKitBankB[];
extern unsigned char wPhraseValues[];
extern unsigned char wPhraseCmd[];
extern unsigned char PhraseRowAttrs0[];
extern unsigned char PhraseRowAttrs1[];
extern unsigned char PhraseRowAttrs2[];
extern unsigned char PhrasePadding[];
extern unsigned char PhraseEmpty[];
extern unsigned char PhraseTrailing[];
extern volatile sfr unsigned char hBgDigitPalette;
extern volatile sfr unsigned char hBgPalette;
extern volatile sfr unsigned char rVBK;
extern void DrawTopBar(void);
extern void WriteChainTranspose(void);
extern void DrawWordRow(void);
extern void DrawAllChanStatus(void);
extern void ScreenPreDraw(void);
extern void DebugTrap(void) nonbanked;
extern void DrawTempoField(void) nonbanked;
extern void LoadPhraseRow(void) nonbanked;
extern void DrawEmptyNote(void) nonbanked;
extern void DrawNoteCell(void) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void PastePhraseSelectionFar(void) nonbanked;
extern void DrawPhraseCursorFar(void) nonbanked;
extern void SetSpriteTile3(unsigned char value) nonbanked;
extern void DrawChainCellFar(unsigned char value) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawPhraseTile(unsigned char value) nonbanked;
extern void SetSpriteX(unsigned char a, unsigned char b) nonbanked;
extern void GetTilemapAddr(unsigned char a, unsigned char b) nonbanked;
extern void ReadKitSampleName(unsigned char a, unsigned char b) nonbanked;
extern void DrawFieldValue(unsigned char a, unsigned char b) nonbanked;
extern void FarCall(unsigned char bank, void (*address)(void)) nonbanked;
extern void FarCallArg(unsigned char bank, unsigned int address, unsigned char arg) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char KitIndexToBank(unsigned char index) nonbanked;
extern unsigned char PhraseCheckColFD(unsigned char row) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;
extern void CopyToBgTilemap(unsigned char x, unsigned char y, unsigned char width,
                            unsigned char height, unsigned char *attrs) nonbanked;

void DrawPhraseScreen(void) nonbanked {
    unsigned char row, value, kit, instr, note, *attrs;
    unsigned int address;
    if (wPhrase == 0xff)
        DebugTrap();
    SetSpriteX(0, 1);
    SetSpriteTile3(0);
    FarCall(1, (unsigned int)DrawTopBar);
    FarCall(6, WriteChainTranspose);
    DrawTempoField();
    LoadPhraseRow();
    wPhraseDrawMode = 0;
    for (row = 0; row < 16; ++row) {
        value = wUsedTableMap[row];
        if (value < 64 && ReadSongByte(1, ((unsigned int)value << 4) + (unsigned int)0xb080) == 2) {
            wPhraseDrawMode = 1;
            break;
        }
    }
    kit = 0xff;
    for (row = 0; row < 16; ++row) {
        instr = wUsedTableMap[row];
        switch (instr) {
        case 64:
            kit = 0xff;
            wKitBankA[row] = 0xfe;
            break;
        case 0xff:
            wKitBankA[row] = kit;
            break;
        default:
            if (ReadSongByte(1, ((unsigned int)instr << 4) + (unsigned int)0xb080) == 2) {
                kit = instr;
                wKitBankA[row] = instr;
            } else {
                kit = 0xff;
                wKitBankA[row] = 0xff;
            }
        }
        hBgDigitPalette = 4;
        hBgPalette = 1;
        GetTilemapAddr(2, row + 2);
        if (kit != 0xff) {
            note = wSongReadBuf[row];
            address = (unsigned int)0xb082 + ((unsigned int)kit << 4);
            value = ReadSongByte(1, address);
            value = KitIndexToBank(value & 63);
            wKitBankA[row] = value;
            hBgDigitPalette = wShadowDigitPal;
            hBgPalette = wShadowPal;
            if (!(note & 0xf0))
                DrawEmptyNote();
            else {
                ReadKitSampleName(value, note >> 4);
                DrawNoteCell();
            }
            hBgDigitPalette = 4;
            hBgPalette = 1;
            address = (unsigned int)0xb089 + ((unsigned int)kit << 4);
            value = ReadSongByte(1, address);
            value = KitIndexToBank(value & 63);
            wKitBankB[row] = value;
            {
                unsigned char sample = note;
                sample &= 15;
                if (!sample)
                    DrawEmptyNote();
                else {
                    ReadKitSampleName(value, sample);
                    DrawNoteCell();
                }
            }
            DrawStringTile20();
        } else {
            if (wPhraseDrawMode)
                DrawString(PhrasePadding);
            if (instr == 64) {
                value = wSongReadBuf[row];
                FarCallArg(31, (unsigned int)DrawWordRow, value);
            } else {
                value = wSongReadBuf[row];
                DrawChainCellFar(value);
            }
            DrawStringTile20();
        }
        if (hGameboyType) {
            attrs = wPhraseDrawMode ? (PhraseCheckColFD(row) ? PhraseRowAttrs1 : PhraseRowAttrs0)
                                    : PhraseRowAttrs2;
            rVBK = 1;
            CopyToBgTilemap(2, row + 2, 13, 1, attrs);
            rVBK = 0;
        }
        if (instr == 0xff)
            DrawString(PhraseEmpty);
        else
            DrawHexByte(instr);
        DrawStringTile20();
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
        value = wPhraseCmd[row];
        DrawPhraseTile(value);
        hBgDigitPalette = 4;
        hBgPalette = 1;
        DrawFieldValue(value, wPhraseValues[row]);
        if (!wPhraseDrawMode)
            DrawString(PhraseTrailing);
    }
    if (!wPhraseCol && PhraseCheckColFD(wPhraseRow))
        ++wPhraseCol;
    if (wCursorMode == 4)
        PastePhraseSelectionFar();
    else
        DrawPhraseCursorFar();
    FarCall(31, (unsigned int)DrawAllChanStatus);
    FarCall(30, (unsigned int)ScreenPreDraw);
}
