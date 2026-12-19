/* Banks 04 + 07: phrase and song screen helpers. */

extern unsigned char wSongCol;
extern unsigned char wSampleNoteString[];
extern unsigned char TxtNoteOff[];
extern unsigned char FxMnemonics[];
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallArg2V(unsigned char bank, unsigned int address,
                         unsigned char a, unsigned char b) nonbanked;
extern void DrawString(unsigned char *text) nonbanked;
extern void DrawStringIndexed(unsigned char index) nonbanked;
extern void DrawChainCell(void);
extern void DrawPhraseCursor(void);
extern void PastePhraseSelection(void);

void DrawChainCellFar(unsigned char row) nonbanked {
    FarCallArg2V(6, (unsigned int)DrawChainCell, wSongCol, row);
}

void DrawPhraseCursorFar(void) nonbanked {
    FarCall(0x1f, (unsigned int)DrawPhraseCursor);
}

void PastePhraseSelectionFar(void) nonbanked {
    FarCall(0x1f, (unsigned int)PastePhraseSelection);
}

void DrawPhraseTile(unsigned char command) nonbanked {
    DrawStringIndexed(!(command > 0x13) ? FxMnemonics[command] : 0x3f);
}

void DrawNoteCell(void) nonbanked {
    unsigned char *text;

    if (wSampleNoteString[0])
        text = wSampleNoteString;
    else
        text = TxtNoteOff;
    DrawString(text);
}

/* ---- Bank 07: song screen ---- */

extern unsigned char wSongRow;
extern unsigned char wSongScroll;
extern unsigned char wPlayMode;
extern unsigned char hGameboyType;
extern unsigned char wPartialRedrawDone;
extern unsigned char *wVramCursor;
extern void SongRowPalettes(unsigned char row) nonbanked;
extern void SongScrollVramUp(void) nonbanked;
extern void SongScrollVramDown(void) nonbanked;
extern void VramCopyRowUp(void) nonbanked;
extern void VramCopyRowDown(void) nonbanked;
extern void ClearSpriteY(unsigned char sprite) nonbanked;
extern void SongUpdatePlayMarker(void) nonbanked;

void SongDrawHeaderLeft(void) nonbanked {
    SongScrollVramUp();
    if (hGameboyType)
        VramCopyRowUp();
    wVramCursor = (unsigned char *)0x9840;
    SongRowPalettes(2);
    wPartialRedrawDone = 1;
}

void SongDrawHeaderRight(void) nonbanked {
    SongScrollVramDown();
    if (hGameboyType)
        VramCopyRowDown();
    wVramCursor = (unsigned char *)0x9a20;
    SongRowPalettes(0x11);
    wPartialRedrawDone = 1;
}

void SongScreenUpdate(void) nonbanked {
    unsigned char sprite;

    if (wPlayMode == 4) {
        SongUpdatePlayMarker();
    } else {
        for (sprite = 0; sprite != 8; sprite++)
            ClearSpriteY(sprite);
    }
}

extern unsigned char wSavedSongCol;
extern unsigned char wSelLeft;
extern void SaveSelectionState(void);
extern void RestoreSelectionState(void);
extern void SndStopAllIfIdle(void);
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern unsigned char ReadSeqByte(unsigned char channel, unsigned char step) nonbanked;
extern unsigned char SongEnterChain(unsigned char chain) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void SongReadCellValue(void) nonbanked;
extern void SongDrawCellHw(void) nonbanked;

void SongBeginSelection(void) nonbanked {
    wSavedSongCol = wSongCol;
    FarCallPointer(5, SaveSelectionState);
    wSelLeft = 0;
    wSongCol = 3;
    FarCall(2, (unsigned int)SndStopAllIfIdle);
    FarCallPointer(5, RestoreSelectionState);
    wSongCol = wSavedSongCol;
}

void SongLoadCursorChain(void) nonbanked {
    unsigned char chain = ReadSeqByte(wSongCol, wSongRow);

    if (chain == 0xff)
        return;
    chain &= 0x7f;
    SongReadCellValue();
    chain = SongEnterChain(chain);
    if (chain != 0xff)
        DrawHexByte(chain);
    SongDrawCellHw();
}
