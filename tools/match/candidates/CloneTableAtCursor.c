extern unsigned char wPhrase;
extern char wPhraseRow;
extern unsigned char PhraseReadCmdSram(unsigned char phrase,
                                       unsigned char row) nonbanked;
extern void WriteWorkRow(unsigned char phrase, unsigned char row,
                         unsigned char value) nonbanked;
extern void DrawPhraseScreen(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallArg2V(unsigned char bank, unsigned int address,
                         unsigned char a, unsigned char b) nonbanked;
extern void RestoreSelectionState(void);
extern void FindFreeTable(void);
extern void CopyTableData(void);

unsigned char CloneTableAtCursor(void) nonbanked {
    unsigned char table;
    unsigned char valid;
    unsigned char clone;

    table = PhraseReadCmdSram(wPhrase, wPhraseRow);
    valid = table < 0x20;
    FarCall(5, (unsigned int)RestoreSelectionState);
    if (!valid)
        return 0;
    clone = FarCallByte(0x1f, (unsigned int)FindFreeTable);
    if (clone == 0xff)
        return 0;
    FarCallArg2V(1, (unsigned int)CopyTableData, table, clone);
    WriteWorkRow(wPhrase, wPhraseRow, clone);
    DrawPhraseScreen();
    return 1;
}
