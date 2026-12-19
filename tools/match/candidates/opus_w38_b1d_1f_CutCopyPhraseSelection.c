/* Phrase clipboard. The note helpers use the current phrase, so their
 * calls to FarCallArg2 and FarCallArg3 omit the unused trailing byte.
 * ReadNoteFar and WriteNoteFar declare these shorter call signatures. */
extern unsigned char wClipboardType, wCursorMode, wPhraseCol, wPhraseRow;
extern unsigned char wSelLeft, wSelRight, wSelTop, wSelBottom;
extern unsigned char wSongCol, wPhrase, PhraseCols[];
extern char TxtCut1F[], TxtCopy1F[];
extern void ShowMessage(char *message) nonbanked;
extern void ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern void InstrHReadCursorCellAt(void) nonbanked;
extern void GetScreenScratchCell(unsigned char col, unsigned char row, unsigned char value) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char ReadNoteFar(unsigned char bank, void *address,
                                 unsigned char row) nonbanked;
extern void WriteNoteFar(unsigned char bank, void *address,
                         unsigned char row, unsigned char value) nonbanked;
extern unsigned char FarCallArg2(unsigned char bank, void *address,
                                 unsigned char phrase, unsigned char row) nonbanked;
extern void FarCallArg3(unsigned char bank, void *address,
                        unsigned char phrase, unsigned char row, unsigned char value) nonbanked;
extern unsigned char PhraseStepPtr(unsigned char row) nonbanked;
extern void WritePhraseNote(unsigned char row, unsigned char value) nonbanked;
extern unsigned char PhraseReadCmdVal(unsigned char phrase, unsigned char row) nonbanked;
extern unsigned char PhraseReadNoteSram(unsigned char phrase, unsigned char row) nonbanked;
extern unsigned char PhraseReadCmdSram(unsigned char phrase, unsigned char row) nonbanked;
extern void WritePhraseInstrument(unsigned char phrase, unsigned char row, unsigned char value) nonbanked;
extern void WritePhraseNoteRaw(unsigned char phrase, unsigned char row, unsigned char value) nonbanked;
extern void WriteWorkRow(unsigned char phrase, unsigned char row, unsigned char value) nonbanked;
extern void CopySelection(void) nonbanked;
extern void DrawPhraseScreen(void) nonbanked;

void CutCopyPhraseSelection(unsigned char cut) nonbanked {
    unsigned char col, row, note;
    unsigned char cutInstrument = cut;

    if (wClipboardType != 1) return;
    ShowMessage(cutInstrument ? TxtCut1F : TxtCopy1F);
    wCursorMode = 2;
    wSelRight = wPhraseCol;
    wSelBottom = wPhraseRow;
    ComparePtrBytes(&wSelLeft, &wSelRight);
    ComparePtrBytes(&wSelTop, &wSelBottom);
    if (wSelLeft == 4) wSelLeft = 3;
    if (wSelRight == 3) wSelRight = 4;
    if (wSelRight == 1 && wSongCol == 2) {
        cutInstrument = 0;
        wSelRight = 2;
    }
    wSelRight++;
    wSelBottom++;
    for (row = wSelTop; row < wSelBottom; row++) {
        for (col = wSelLeft; col < wSelRight; col++) {
            wPhraseCol = col;
            wPhraseRow = row;
            InstrHReadCursorCellAt();
            switch (col) {
            case 0:
                if (PhraseCols[row] != 0xff) {
                    note = ReadNoteFar(4, (void *)(unsigned int)PhraseStepPtr, row);
                    GetScreenScratchCell(0, row, note >> 4);
                    if (cut)
                        WriteNoteFar(4, (void *)(unsigned int)WritePhraseNote, row, note & 0x0f);
                }
                if (wSelRight != 1 || wSongCol != 2) break;
                GetScreenScratchCell(1, row, 0xff);
                cutInstrument = 0;
                /* The wave channel shares this selection with the instrument column. */
                goto instrument;
            case 1:
                if (PhraseCols[row] == 0xff) {
                    GetScreenScratchCell(0, row, 0);
                    GetScreenScratchCell(1, row,
                        ReadNoteFar(4, (void *)(unsigned int)PhraseStepPtr, row));
                    if (cut)
                        WriteNoteFar(4, (void *)(unsigned int)WritePhraseNote, row, 0);
                } else {
                    note = ReadNoteFar(4, (void *)(unsigned int)PhraseStepPtr, row);
                    GetScreenScratchCell(1, row, note & 0x0f);
                    if (cut)
                        WriteNoteFar(4, (void *)(unsigned int)WritePhraseNote, row, note & 0xf0);
                }
                break;
            case 2:
            instrument:
                GetScreenScratchCell(2, row,
                    FarCallArg2(4, (void *)(unsigned int)PhraseReadCmdVal, wPhrase, row));
                if (cutInstrument)
                    FarCallArg3(4, (void *)(unsigned int)WritePhraseInstrument, wPhrase, row, 0xff);
                break;
            case 3:
                GetScreenScratchCell(3, row,
                    FarCallArg2(4, (void *)(unsigned int)PhraseReadNoteSram, wPhrase, row));
                if (cut)
                    FarCallArg3(4, (void *)(unsigned int)WritePhraseNoteRaw, wPhrase, row, 0);
                break;
            case 4:
                GetScreenScratchCell(4, row,
                    FarCallArg2(4, (void *)(unsigned int)PhraseReadCmdSram, wPhrase, row));
                if (cut)
                    FarCallArg3(4, (void *)(unsigned int)WriteWorkRow, wPhrase, row, 0);
                break;
            }
        }
    }
    if (wSelRight == 1) wSelRight = 3;
    FarCall(0x1c, (unsigned int)CopySelection);
    wPhraseCol = wSelLeft;
    wPhraseRow = wSelTop;
    FarCall(4, (unsigned int)DrawPhraseScreen);
}
