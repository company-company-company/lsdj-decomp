/* Bank 06 speech-word screen (screen idx 12). The disassembly's
 * DrawSampleNameFull label is the middle of this function's row loop. */

extern volatile sfr unsigned char hBgDigitPalette, hBgPalette;
extern unsigned int wVramCursor;
extern unsigned char wSpeechCursorRow;
extern unsigned char wShadowDigitPal, wShadowPal;
extern char wSampleNoteString[];
extern char TxtWord[];        /* "WORD " */
extern char TxtWordDashes[];  /* "--- " (empty allophone) */

extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void DrawTopBar(void);
extern void DrawAllChanStatus(void);
extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawTempoField(void) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void GetTilemapAddr(unsigned char x, unsigned char y) nonbanked;
extern unsigned char MulU8(unsigned char left, unsigned char right) nonbanked;
extern unsigned char ModU8(unsigned char value, unsigned char divisor) nonbanked;
extern unsigned char ChainScaleValue(unsigned char value) nonbanked;
extern void ReadKitSampleName(unsigned char note, unsigned char sample) nonbanked;
extern unsigned char ReadSongByte(unsigned char bank, unsigned char *address) nonbanked;
extern void ChainDrawWaveCellHw(void) nonbanked;

void DrawWordScreen(void) nonbanked {
    unsigned char *cell;
    unsigned char i;
    unsigned char value;

    FarCall(1, (unsigned int)DrawTopBar);
    wVramCursor = 0x9800;
    hBgDigitPalette = 4;
    hBgPalette = 1;
    DrawString(TxtWord);

    /* word_names[42][3] at $BDD0 */
    cell = (unsigned char *)0xbdd0 + (unsigned int)MulU8(wSpeechCursorRow, 3);
    for (i = 0; i < 3; i++) {
        value = ReadSongByte(0, cell);
        if (!value)
            break;
        DrawStringIndexed(value);
        cell++;
    }
    DrawTempoField();
    FarCall(0x1f, (unsigned int)DrawAllChanStatus);

    /* words[42][16] allophone/length pairs at $B890 */
    cell = (unsigned char *)0xb890 + ((unsigned int)wSpeechCursorRow << 5);
    for (i = 0; i < 16; i++) {
        unsigned char allophone;

        GetTilemapAddr(2, i + 2);
        hBgDigitPalette = 4;
        hBgPalette = 1;
        allophone = ReadSongByte(0, cell++);
        if (allophone) {
            unsigned char sample;

            allophone--;
            sample = ModU8(allophone, 15) + 1;
            ReadKitSampleName(ChainScaleValue(allophone), sample);
            DrawString(wSampleNoteString);
            DrawStringTile20();
        } else {
            DrawString(TxtWordDashes);
        }
        hBgDigitPalette = wShadowDigitPal;
        hBgPalette = wShadowPal;
        DrawHexByte(ReadSongByte(0, cell++));
    }
    ChainDrawWaveCellHw();
}
