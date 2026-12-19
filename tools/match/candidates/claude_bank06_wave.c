/* Bank 06 wave-screen callers of the leaf helpers in claude_bank06.c. */

extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned char wWaveCursor;

/* Pointer and word spellings share FarCall's two-byte bank-call ABI. */
extern void FarCallPointer(unsigned char bank, void (*address)(void)) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTopBar(void);
extern void MapDrawTopRow(void);
extern unsigned char ChainReadPhraseNote(unsigned char position) nonbanked;
extern void AccessWaveFrame(unsigned char position, unsigned char value) nonbanked;
extern void ChainSetCursorSprite(void) nonbanked;
extern void ChainDrawWaveform(void) nonbanked;
extern void ChainDrawCursorByte(void) nonbanked;
extern void ChainDrawRow16(void) nonbanked;

void DrawWaveScreen(void) nonbanked {
    ChainDrawWaveform();
    hBgDigitPalette = 4;
    hBgPalette = 1;
    FarCall(1, (unsigned int)DrawTopBar);
    ChainDrawRow16();
    FarCallPointer(5, MapDrawTopRow);
}

void DrawWaveCursor(unsigned char offset) nonbanked {
    unsigned char cursor = (wWaveCursor + offset) & 0x1f;
    AccessWaveFrame(cursor, ChainReadPhraseNote(wWaveCursor));
    ChainDrawCursorByte();
    wWaveCursor = cursor;
    ChainDrawCursorByte();
    ChainSetCursorSprite();
}

extern void ChainWriteCursorPair(unsigned char *first, unsigned char *second) nonbanked;
extern void LoadKitSampleInfo(unsigned char position) nonbanked;

/* Redraw every frame column touched by the current selection. */
void ChainWriteWaveA(void) nonbanked {
    unsigned char start, end;

    ChainWriteCursorPair(&start, &end);
    /* Round down to the first nibble of the byte (char mask, as written). */
    for (start = start & (char)0xfe; start < end; start += 2)
        LoadKitSampleInfo(start >> 1);
}
