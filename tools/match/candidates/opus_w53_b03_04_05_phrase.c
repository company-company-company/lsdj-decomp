/* Pasting a table command shifts the source columns to the phrase layout.
 * On kit channels the two note columns can exchange their nibble roles. */
extern unsigned char wClipboardType;
extern char wSelLeft;
extern char wSelRight;
extern unsigned char wSelTop;
extern unsigned char wSelBottom;
extern unsigned char wPhraseRow;
extern unsigned char wPhrase;
extern unsigned char wSongCol;
extern char TxtPaste04[];
extern void ShowMessage(char *message) nonbanked;
extern unsigned char PhraseCheckEditContext(unsigned char row) nonbanked;
/* The bank-local helper's internal linkage gives SDCC two _DATA spills.
 * SDCC emits an external reference resolved to the separately matched helper. */
static unsigned char PhraseCurNoteIsKit(void) nonbanked;
extern unsigned char PhraseStepPtr(unsigned char row) nonbanked;
extern unsigned char GetScreenScratchCell2(unsigned char col, unsigned char row) nonbanked;
extern void WritePhraseNote(unsigned char row, unsigned char note) nonbanked;
extern void WritePhraseInstrument(unsigned char phrase, unsigned char row, unsigned char value) nonbanked;
extern void WritePhraseNoteRaw(unsigned char phrase, unsigned char row, unsigned char value) nonbanked;
extern void WriteWorkRow(unsigned char phrase, unsigned char row, unsigned char value) nonbanked;

void PhraseHandleInput(void) nonbanked {
    char col;
    unsigned char row;
    char left = wSelLeft, right = wSelRight;
    unsigned char shift = 0;
    unsigned char note, swap, valueCol, commandCol;

    if (wClipboardType == 5) {
        if (wSelRight - wSelLeft != 2)
            return;
        switch (wSelLeft) {
        case 2: shift = -1; break;
        case 4: shift = 1; break;
        default: return;
        }
        wSelLeft = 3;
        wSelRight = 5;
    }
    row = wSelTop;
    valueCol = 4 + shift;
    commandCol = 3 + shift;
    for (; row < wSelBottom; ++row) {
        for (col = wSelRight - 1; col >= wSelLeft; --col) {
            swap = PhraseCheckEditContext(row);
            if (swap && col < 2)
                col ^= 1;
            switch (col) {
            case 0:
                if (PhraseCurNoteIsKit()) {
                    note = GetScreenScratchCell2(swap, row);
                    if (note != 0xff) {
                        note = note << 4;
                        note += PhraseStepPtr(wPhraseRow) & 15;
                        WritePhraseNote(wPhraseRow, note);
                    }
                }
                break;
            case 1:
                note = GetScreenScratchCell2(1 ^ swap, row);
                if (wSongCol == 3 || note != 0xff) {
                    if (PhraseCurNoteIsKit())
                        note = (PhraseStepPtr(wPhraseRow) & 0xf0) + note;
                    WritePhraseNote(wPhraseRow, note);
                }
                break;
            case 2:
                WritePhraseInstrument(wPhrase, wPhraseRow, GetScreenScratchCell2(2, row));
                break;
            case 3:
                WritePhraseNoteRaw(wPhrase, wPhraseRow, GetScreenScratchCell2(commandCol, row));
                break;
            case 4:
                WriteWorkRow(wPhrase, wPhraseRow, GetScreenScratchCell2(valueCol, row));
                break;
            }
            if (swap && col < 2)
                col ^= 1;
        }
        if ((char)++wPhraseRow == 16)
            wPhraseRow = 0;
    }
    if (shift) {
        wSelLeft = left;
        wSelRight = right;
    }
    if ((unsigned char)(wSelBottom - wSelTop) > 1)
        ShowMessage(TxtPaste04);
}
