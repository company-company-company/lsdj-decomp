extern unsigned char wPhrase;
extern char wPhraseRow;
extern char wStrBuffer[];
extern char TxtCannotClone[];
extern unsigned char TxtClonedInstr[];
extern unsigned char PhraseReadCmdValCursor(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void FarCallPointer(unsigned char bank, void (*function)(void)) nonbanked;
extern unsigned char FarCallByte(unsigned char bank, unsigned int address) nonbanked;
extern void strcpy(char *dst, const char *src) nonbanked;
extern void ShowMessage(unsigned char *text) nonbanked;
extern void CopyInstrBytes(unsigned char src, unsigned char dst) nonbanked;
extern void SetColInstrument(unsigned char instrument) nonbanked;
extern void WritePhraseInstrument(unsigned char phrase, unsigned char row,
                                  unsigned char instrument) nonbanked;
extern void DrawPhraseScreen(void) nonbanked;
extern void RestoreSelectionState(void);
extern void DrawMessageBar(void);
extern void AllocNextFreeInstr(void);

void CloneInstrAtCursor(void) nonbanked {
    unsigned char instrument;
    unsigned char invalid;
    unsigned char clone;

    instrument = PhraseReadCmdValCursor();
    invalid = !(instrument < 0x40);
    FarCall(5, (unsigned int)RestoreSelectionState);
    if (invalid) {
        strcpy(wStrBuffer, TxtCannotClone);
        FarCallPointer(1, DrawMessageBar);
        return;
    }
    clone = FarCallByte(0x1f, (unsigned int)AllocNextFreeInstr);
    if (clone == 0xff)
        return;
    CopyInstrBytes(instrument, clone);
    SetColInstrument(clone);
    WritePhraseInstrument(wPhrase, wPhraseRow, clone);
    DrawPhraseScreen();
    ShowMessage(TxtClonedInstr);
}
