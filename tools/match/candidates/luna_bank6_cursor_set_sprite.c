extern unsigned char wWaveCursor;
extern unsigned char wWaveSelStart;
extern unsigned char wCursorMode;
extern void ChainScanCmd(unsigned char mode, unsigned char value) nonbanked;

void ChainSetCursorSprite(void) nonbanked {
    unsigned char cursor = (unsigned char)(wWaveCursor * 4 + 24);
    unsigned char selection = (unsigned char)(wWaveSelStart * 4 + 24);
    if (wCursorMode != 4) selection = cursor;
    ChainScanCmd(selection, cursor);
}
