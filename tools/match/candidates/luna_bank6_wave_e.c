extern unsigned char wWaveCursor;
extern unsigned char ChainReadPhraseNote(unsigned char row) nonbanked;
extern void AccessWaveFrame(unsigned char cursor, unsigned char value) nonbanked;
extern void ChainDrawCursorByte(void) nonbanked;
extern void ChainSetCursorSprite(void) nonbanked;

void DrawWaveCursor(unsigned char offset) nonbanked {
    unsigned char cursor = (wWaveCursor + offset) & 0x1f;
    unsigned char value = ChainReadPhraseNote(wWaveCursor);
    AccessWaveFrame(cursor, value);
    ChainDrawCursorByte();
    wWaveCursor = cursor;
    ChainDrawCursorByte();
    ChainSetCursorSprite();
}
