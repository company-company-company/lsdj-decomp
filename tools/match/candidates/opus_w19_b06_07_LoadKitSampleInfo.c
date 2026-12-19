extern unsigned char wWaveEmptyRows[8];
extern unsigned char wShadowDigitPal, wShadowPal, wSelectDigitPal, wSelectPal;
extern volatile unsigned char hGameboyType;
extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char ChainReadPhraseNote(unsigned char index) nonbanked;
extern unsigned char *ChainCalcSampleAddr(unsigned char x, unsigned char y) nonbanked;
extern void WriteVramByteSafe(unsigned char *dest, unsigned char tile) nonbanked;
extern void MemSet(unsigned char *dest, unsigned char value, unsigned int size) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;

#define WAVE_TILE(n) (hGameboyType ? (n) : (n) + 0x8a)

void LoadKitSampleInfo(unsigned char column) nonbanked {
    unsigned char left, right, y, other;
    unsigned char *dest;

    left = ChainReadPhraseNote(column * 2);
    right = ChainReadPhraseNote(column * 2 + 1);
    y = left >> 1;
    other = right >> 1;
    dest = ChainCalcSampleAddr(column + 2, 13 - y);
    MemSet(wWaveEmptyRows, 1, 8);
    wWaveEmptyRows[y] = 0;
    wWaveEmptyRows[other] = 0;

    if (y == other) {
        WriteVramByteSafe(dest, left & 1
            ? (right & 1 ? WAVE_TILE(0x54) : WAVE_TILE(0x55))
            : (right & 1 ? WAVE_TILE(0x56) : WAVE_TILE(0x57)));
    } else {
        WriteVramByteSafe(dest, left & 1 ? WAVE_TILE(0x50) : WAVE_TILE(0x53));
        dest = ChainCalcSampleAddr(column + 2, 13 - other);
        WriteVramByteSafe(dest, right & 1 ? WAVE_TILE(0x51) : WAVE_TILE(0x52));
    }
    dest = ChainCalcSampleAddr(column + 2, 6);
    for (y = 7; ; --y) {
        if (wWaveEmptyRows[y])
            WriteVramByteSafe(dest, 3);
        if (!y)
            break;
        dest += 32;
    }
    if (column & 2) {
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
    } else {
        hBgDigitPalette = wSelectDigitPal;
        hBgPalette = wSelectPal;
    }
    if (column & 8)
        GetTilemapAddr((column << 1) - 14, 14);
    else
        GetTilemapAddr(column * 2 + 2, 5);
    DrawByte(ChainReadPhraseNote(column * 2));
    DrawByte(ChainReadPhraseNote(column * 2 + 1));
}
