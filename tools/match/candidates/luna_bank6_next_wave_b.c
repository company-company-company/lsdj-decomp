extern unsigned char ChainReadPhraseNote(unsigned char row) nonbanked;
extern void AccessWaveFrame(unsigned char row, unsigned char value) nonbanked;
extern void ChainWriteCursorPair(unsigned char *first, unsigned char *second) nonbanked;
extern void ChainWriteWaveA(void) nonbanked;

void ChainWriteWaveB(void) nonbanked {
    unsigned char start, end;
    unsigned char note;
    ChainWriteCursorPair(&start, &end);
    while (start < --end) {
        note = ChainReadPhraseNote(start);
        AccessWaveFrame(start, ChainReadPhraseNote(end));
        AccessWaveFrame(end, note);
        ++start;
    }
    ChainWriteWaveA();
}
