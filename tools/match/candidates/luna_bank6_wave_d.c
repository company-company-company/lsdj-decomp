extern unsigned char ChainReadPhraseNote(unsigned char row) nonbanked;
extern void AccessWaveFrame(unsigned char row, unsigned char value) nonbanked;
extern void ChainWriteCursorPair(unsigned char *first, unsigned char *second) nonbanked;
extern void ChainWriteWaveA(void) nonbanked;

void ChainWriteWaveD(unsigned char amount) nonbanked {
    unsigned char row;
    unsigned char limit;
    unsigned char note;

    ChainWriteCursorPair(&row, &limit);
    while (row < limit) {
        note = ChainReadPhraseNote(row);
        note += amount;
        AccessWaveFrame(row, note);
        row++;
    }
    ChainWriteWaveA();
}
