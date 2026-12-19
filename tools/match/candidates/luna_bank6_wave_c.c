extern unsigned char ChainReadPhraseNote(unsigned char row) nonbanked;
extern void AccessWaveFrame(unsigned char row, unsigned char value) nonbanked;
extern void ChainWriteCursorPair(unsigned char *first, unsigned char *second) nonbanked;
extern void ChainWriteWaveA(void) nonbanked;

void ChainWriteWaveC(void) nonbanked {
    unsigned char row;
    unsigned char limit;
    unsigned char note;

    ChainWriteCursorPair(&row, &limit);
    while (row < limit) {
        note = ChainReadPhraseNote(row);
        note = 15 - note;
        AccessWaveFrame(row, note);
        row++;
    }
    ChainWriteWaveA();
}
