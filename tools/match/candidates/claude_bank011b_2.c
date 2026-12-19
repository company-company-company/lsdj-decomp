/* Banks 01 + 1B: core UI / project screen helpers (LSDJ 9.4.2). */
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address, unsigned char value) nonbanked;
extern void DebugTrap(void) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;
extern unsigned char SpeedGlyphTiles[];
extern unsigned char wSyncMode;
extern unsigned char wTempo;
extern unsigned char wTempoMode;
extern unsigned char wKeyDelay;
extern unsigned char wKeyRepeat;
extern unsigned char wCurrentScreen;
extern unsigned char wHelpOpenEntry;
extern unsigned char wHelpCursorRow;
extern unsigned char wKbdCursorRow;
extern unsigned char wKbdCursorCol;
extern unsigned int GetTempoTimerValue(void) nonbanked;
extern void DrawTempo(unsigned int value) nonbanked;
extern void ProjDrawHelpEntry(unsigned char highlighted) nonbanked;
extern void DrawStringAtXY(void) nonbanked;
extern void ProjRedrawHelpSel(void) nonbanked;
extern void RedrawScreen(void) nonbanked;
extern void UiDrawTextHw(void) nonbanked;
extern char TxtOn[];
extern char TxtOff[];
extern unsigned char hGameboyType;
extern volatile sfr unsigned char hBgPalette;
extern volatile sfr unsigned char hBgDigitPalette;
extern unsigned char wSelectDigitPal;
extern unsigned char wSelectPal;
extern unsigned char wSyncMode2;
extern unsigned char wRedrawPending;
extern char *HelpMenuPtrs[];
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern unsigned char GetNextButtons(void) nonbanked;
extern void ClearBgTilemap(void) nonbanked;
extern void DrawProjectScreen(void) nonbanked;
extern void MapDrawTopRow(void) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern void memcpy(void *dst, const void *src, unsigned int count) nonbanked;
extern unsigned char wIsCGB;
extern unsigned char wNotePeriodLo[];
extern unsigned char wNotePeriods[];
extern unsigned char PitchCurve[];
extern unsigned char PitchCurveCgb[];
extern unsigned char NoteFreqTable[];
extern unsigned char NoteFreqDeltaTable[];
extern unsigned char *wMsgStrPtr;
extern unsigned int wVramCursor;
extern unsigned char wMsgTimer;
extern unsigned char wMsgPanelShown;
extern unsigned char wSampleNoteString[];
extern volatile sfr unsigned char rVBK;
extern unsigned char *GetScreenPalette(void) nonbanked;
extern void UiDrawScreenCgb(unsigned char *screen) nonbanked;
extern void UiDrawScreenDmg(unsigned char *screen) nonbanked;
extern unsigned char ReadCurInstrByte(unsigned char offset) nonbanked;
extern char PitchSpeedNames[4][5];
extern void DrawSpeedGlyph(unsigned char value) nonbanked;
extern char TxtStep[];
extern char TxtTick[];
extern char TxtDrum[];
extern char TxtFast[];
extern unsigned char HelpSelectLines[];
extern char **HelpSelectPagePtrs[];
extern int StringLength(const char *text) nonbanked;
extern void DrawNameEditArrows(char *text) nonbanked;
extern void SetOAMByte(unsigned int offset, unsigned char value) nonbanked;
extern unsigned char wEnvPlotX;
extern signed char wDecompBuf[];
extern volatile sfr unsigned char rLCDC;
extern volatile sfr unsigned char rBGP;
extern volatile sfr unsigned char rOBP0;
extern unsigned char wBootHwId;
extern unsigned char wColorSet;
extern unsigned char wFileNameTmp[];
extern unsigned int ColorSetPalettes[];
extern unsigned char MulU8(unsigned char a, unsigned char b) nonbanked;
extern void set_bkg_palette(unsigned char first, unsigned char count, unsigned int *data) nonbanked;
extern void UiLoadObjPalette(unsigned char first, unsigned char count, unsigned int *data) nonbanked;
extern unsigned char wSelLeft;
extern unsigned char wSelTop;
extern unsigned char wSelRight;
extern unsigned char wSelBottom;
extern unsigned char wClipboardType;
extern unsigned char wClipboardType_p1;
extern unsigned char wCursorMode;
extern unsigned char wLiveMode;
extern unsigned char wClipboardBuf[];
extern unsigned char wClipboardSave[];
extern void ResetWorkState(void) nonbanked;
extern unsigned char rRAMG; /* MBC RAM-enable latch at $0000 */
extern unsigned char wColPhrase[];
extern unsigned char wSongCol;
extern unsigned char wClockFrame60;
extern unsigned char wFrameCounter;
extern unsigned char wFrameCounterHi;
extern unsigned char wPlayMode;
extern volatile unsigned char wProjDrawScratch;
extern char TxtPctDColon[];
extern char TxtPctD01[];
extern void DrawFormat(char *format, unsigned int value) nonbanked;
extern void MarkPhraseUsed(unsigned char phrase) nonbanked;
extern void ShowOutOfMemory(void) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern void GetScreenScratchCell(unsigned char row, unsigned char col, unsigned char value) nonbanked;
extern void ShowMessage(char *text) nonbanked;
extern void WriteInstrByte(unsigned char instrument, unsigned char field, unsigned char value) nonbanked;
extern void CopyInstrName(unsigned char instrument) nonbanked;
extern void CopyTableData(unsigned char source, unsigned char destination) nonbanked;
extern unsigned char FindFreeTable(void) nonbanked;
extern void CopySelection(void) nonbanked;
extern char TxtCopiedInstr[];
extern char TxtClonedTable[];
extern unsigned char InstrTableFieldIdx[];
extern unsigned char wNameEditBuf[];
extern unsigned char wInstrField;
extern unsigned char wInstrument;
extern unsigned char GetScreenScratchCell2(unsigned char column, unsigned char row) nonbanked;
extern void WriteInstrName(unsigned char instrument) nonbanked;
extern void DrawInstrumentScreen(void) nonbanked;
extern char TxtPastedInstr[];
extern unsigned char wSelectHeld;
extern void CopyToBgTilemap(unsigned char x, unsigned char y, unsigned char width, unsigned char height, unsigned char *source) nonbanked;
extern unsigned char MsgBarAttrRow[];
extern char TxtBlank5[];
extern void DrawTopBar(void) nonbanked;
extern char wStrBuffer[];
extern unsigned char wColorSet_p1;
extern void MemSet(void *destination, unsigned char value, unsigned int count) nonbanked;
extern void WriteVramByteSafe(unsigned char *address, unsigned char value) nonbanked;
extern unsigned char wOamDirty;
extern unsigned char wOamBuffer[];
extern char *strcpy(char *destination, const char *source) nonbanked;
extern char TxtSpch[];
extern void ProjRamRoutine(void) nonbanked;
extern unsigned char ProjScreenGfx[];
extern void CopySong16(unsigned char bank, unsigned int source, unsigned int destination) nonbanked;
extern unsigned char wShadowDigitPal;
extern unsigned char wShadowPal;
extern unsigned char wKbdLetterPos;
extern unsigned char ExpoCurve16[];
extern int Abs16(int value) nonbanked;
extern char SyncModeNames[];
extern char TxtSyncLsdj[];
extern char TxtSyncMidi[];
extern char TxtSyncKeybd[];
extern char TxtSyncAnaIn[];
extern char TxtSyncAnOut[];
extern char TxtSyncPs2[];
extern char TxtSyncTicksStep[];
extern char TxtSyncBlank[];
extern unsigned char ProjSyncModeIs567(void) nonbanked;

void UiLoadHwTables(void) nonbanked {
    memcpy(wNotePeriodLo, wIsCGB ? PitchCurveCgb : PitchCurve, 0xd8);
    memcpy(wNotePeriods, wIsCGB ? NoteFreqDeltaTable : NoteFreqTable, 0xd8);
}

void FreeChain(unsigned char chain) nonbanked {
    unsigned char *pointer;
    if (chain >= 0x80) DebugTrap();
    pointer = (unsigned char *)0xbea2 + (chain >> 3);
    chain &= 7;
    WriteSongByte(1, (unsigned int)pointer, ReadSongByte(1, (unsigned int)pointer) & (0xff - (1 << chain)));
}

void DrawSpeedModeName(unsigned char flags) nonbanked {
    if (flags & 0x80) DrawString(TxtStep);
    else if (flags & 0x10) DrawString(TxtTick);
    else if ((flags & 0x40) && ReadCurInstrByte(0) != 2) DrawString(TxtDrum);
    else DrawString(TxtFast);
    DrawSpeedGlyph(flags);
}

void DrawOnOffName(unsigned char flags) nonbanked {
    char *text;
    if (flags & 0x20) text = TxtOff;
    else text = TxtOn;
    DrawString(text);
}

void CopyInstrument(void) nonbanked {
    unsigned char i;
    ShowMessage(TxtCopiedInstr);
    wClipboardType = 6;
    wCursorMode = 2;
    for (i = 0; i < 16; i++) GetScreenScratchCell(0, i, ReadCurInstrByte(i));
    CopyInstrName(wInstrument);
    for (i = 0; i < 5; i++) GetScreenScratchCell(1, i, wNameEditBuf[i]);
    wSelLeft = 0;
    wSelRight = 2;
    wSelTop = 0;
    wSelBottom = 16;
    FarCall(0x1c, (unsigned int)CopySelection);
}

void CopySong16(unsigned char bank, unsigned int source, unsigned int destination) nonbanked {
    unsigned char i;
    for (i = 0; i < 16; i++) {
        WriteSongByte(bank, destination, ReadSongByte(bank, source));
        source += 1;
        destination += 1;
    }
}

void PasteInstrument(void) nonbanked {
    unsigned char i;
    if (wInstrument == 0x40) return;
    if (wCursorMode != 2) return;
    if (!wSelectHeld) return;
    if (wClipboardType != 6) return;
    for (i = 0; i < 16; i++) WriteInstrByte(wInstrument, i, GetScreenScratchCell2(0, i));
    for (i = 0; i < 5; i++) wNameEditBuf[i] = GetScreenScratchCell2(1, i);
    WriteInstrName(wInstrument);
    if (hGameboyType) ClearBgTilemap();
    UiDrawTextHw();
    FarCall(3, (unsigned int)DrawInstrumentScreen);
    ShowMessage(TxtPastedInstr);
}

void ResetEditorState(unsigned char preserve) nonbanked {
    unsigned char left = wSelLeft;
    unsigned char top = wSelTop;
    unsigned char right = wSelRight;
    unsigned char bottom = wSelBottom;
    unsigned char clipboard = wClipboardType;
    unsigned char clipboard2 = wClipboardType_p1;
    unsigned char mode = wCursorMode;
    unsigned char live = wLiveMode;
    if (preserve) memcpy(wClipboardSave, wClipboardBuf, 0xfc);
    rRAMG = 0x0a;
    ResetWorkState();
    rRAMG = 0x00;
    if (preserve) {
        memcpy(wClipboardBuf, wClipboardSave, 0xfc);
        wSelLeft = left;
        wSelRight = right;
        wSelTop = top;
        wSelBottom = bottom;
        wClipboardType = clipboard;
        wClipboardType_p1 = clipboard2;
        wCursorMode = mode;
        wLiveMode = live;
    }
}

void DrawStringAtXY(void) nonbanked {
    unsigned char row;
    for (row = 0; HelpMenuPtrs[row]; row++) {
        GetTilemapAddr(0, row);
        DrawString(HelpMenuPtrs[row]);
    }
}

void ProjDrawHelpEntry(unsigned char normal) nonbanked {
    unsigned char line = HelpSelectLines[wHelpCursorRow];
    unsigned char length = StringLength(HelpMenuPtrs[line]);
    DrawTextField(0, line, length, normal ? 0 : 2);
}

void GotoProjectScreen(void) nonbanked {
    wCurrentScreen = 9;
    FarCall(4, (unsigned int)RedrawScreen);
}

void ProjDrawNameFieldHw(void) nonbanked {
    unsigned char x = wKbdCursorCol + 5;
    unsigned char y = wKbdCursorRow + 8;
    DrawTextField(x, y, 1, hGameboyType ? 3 : 2);
}

void ProjDrawNameField(void) nonbanked {
    DrawTextField(wKbdCursorCol + 5, wKbdCursorRow + 8, 1, 0);
}

void SaveSyncMode(void) nonbanked {
    WriteSongByte(1, 0xbfbd, wSyncMode);
}

void DrawSyncMode2Field(void) nonbanked {
    hBgDigitPalette = wSelectDigitPal;
    hBgPalette = wSelectPal;
    DrawHexByte(wSyncMode2);
    WriteSongByte(1, 0xbfbf, wSyncMode2);
}

void SaveTempoProps(void) nonbanked {
    WriteSongByte(1, 0xbfb4, wTempo);
    WriteSongByte(1, 0xbfcc, wTempoMode);
}

void ProjCommitVram(void) nonbanked {
    DrawTempo(GetTempoTimerValue());
}

void DrawKeyRepeatField(void) nonbanked {
    DrawByte(wKeyDelay);
    DrawStringIndexed('/');
    DrawByte(wKeyRepeat);
}

void ProjectScreenRefresh(void) nonbanked {
    while (GetNextButtons()) ;
    while (!GetNextButtons()) ;
    if (hGameboyType) ClearBgTilemap();
    FarCall(1, (unsigned int)UiDrawTextHw);
    DrawProjectScreen();
    FarCallPointer(5, MapDrawTopRow);
    wRedrawPending = 0;
}
