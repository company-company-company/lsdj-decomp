/* PhraseCheckEditContext: determine whether the phrase edit context is active. */

extern unsigned char wSongCol;
extern signed char wPhraseCol;
extern unsigned char wSelLeft;
extern unsigned char PhraseCurNoteIsKit(void) nonbanked;
extern unsigned char GetScreenScratchCell2(unsigned char row,
                                           unsigned char which) nonbanked;

unsigned char PhraseCheckEditContext(unsigned char row) nonbanked {
    unsigned char value;
    if (wSongCol != 2)
        return 0;
    if (wPhraseCol > 1)
        return 0;
    if (wSelLeft > 1)
        return 0;
    if (!PhraseCurNoteIsKit())
        return 0;
    if (wPhraseCol == 0)
        return wSelLeft == 1;
    value = GetScreenScratchCell2(1, row);
    return value == 0xff;
}
