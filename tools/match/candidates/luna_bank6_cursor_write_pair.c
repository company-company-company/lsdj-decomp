extern unsigned char wWaveCursor;
extern unsigned char wWaveSelStart;
extern unsigned char wCursorMode;

void ChainWriteCursorPair(unsigned char *first, unsigned char *second) nonbanked {
    unsigned char value;
    unsigned int left = (unsigned int)first;
    unsigned int right;
    *(unsigned char *)left = wWaveCursor;
    right = (unsigned int)second;
    *(unsigned char *)right = wWaveCursor;
    if (wCursorMode == 4) {
        if (wWaveSelStart < wWaveCursor) *(unsigned char *)left = wWaveSelStart;
        else *(unsigned char *)right = wWaveSelStart;
    }
    value = *(unsigned char *)right;
    *(unsigned char *)right = value + 1;
}
