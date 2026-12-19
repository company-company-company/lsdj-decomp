extern unsigned char wWaveSelStart;
extern unsigned char wWaveSelEnd;
extern unsigned char wWaveCursor;
extern unsigned char GetScreenScratchCell2(unsigned char row,
                                           unsigned char col) nonbanked;
extern void AccessWaveFrame(unsigned char cursor, unsigned char value) nonbanked;
extern const unsigned char TxtPaste[];
extern void ShowMessage(const unsigned char *message) nonbanked;
extern void ChainDrawRow16(void) nonbanked;
extern void ChainSetCursorSprite(void) nonbanked;

void ChainReadCursorInput(void) nonbanked {
    unsigned char cursor;
    wWaveSelStart = GetScreenScratchCell2(0, 0x10);
    wWaveSelEnd = GetScreenScratchCell2(0, 0x11);
    cursor = wWaveSelStart;
    while (cursor != wWaveSelEnd) {
        unsigned char value = GetScreenScratchCell2(0, cursor >> 1);
        if (!(cursor & 1))
            value >>= 4;
        else
            value &= 0x0f;
        AccessWaveFrame(wWaveCursor, value);
        ++cursor;
        ++wWaveCursor;
        wWaveCursor &= 0x1f;
    }
    ShowMessage(TxtPaste);
    ChainDrawRow16();
    ChainSetCursorSprite();
}
