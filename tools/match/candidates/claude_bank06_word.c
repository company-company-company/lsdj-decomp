/* Bank 06 speech-word editor cells (word screen, screen idx 12). */

extern unsigned char wWordEditRow, wWordEditCol;
extern volatile unsigned char hGameboyType;
extern unsigned char WordColXTable[2];      /* $4022: 2, 6 */
extern unsigned char WordColWidthTable[2];  /* $4024: 3, 2 */

extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void ChainDrawWaveCell(void) nonbanked {
    unsigned char width = WordColWidthTable[wWordEditCol];
    unsigned char row = wWordEditRow + 2;
    unsigned char x = WordColXTable[wWordEditCol];

    DrawTextField(x, row, width, wWordEditCol);
}

void ChainDrawWaveCellHw(void) nonbanked {
    unsigned char palette = hGameboyType ? 3 : 2;
    unsigned char width = WordColWidthTable[wWordEditCol];
    unsigned char row = wWordEditRow + 2;
    unsigned char x = WordColXTable[wWordEditCol];

    DrawTextField(x, row, width, palette);
}

extern unsigned char wSpeechCursorRow;
extern unsigned char ReadSongByte(unsigned char bank, unsigned int address) nonbanked;
extern void WriteSongByte(unsigned char bank, unsigned int address,
                          unsigned char value) nonbanked;

/* words[42][32] at SRAM bank 0 $B890: allophone + length pairs. */
unsigned char AccessWord(void) nonbanked {
    unsigned int cell = 0xb890 + ((unsigned int)wSpeechCursorRow << 5);
    cell += wWordEditCol;
    cell += (unsigned char)(wWordEditRow * 2);
    return ReadSongByte(0, cell);
}

void WriteWordCell(unsigned char value) nonbanked {
    unsigned int cell = 0xb890 + ((unsigned int)wSpeechCursorRow << 5);
    cell += wWordEditCol;
    cell += (unsigned char)(wWordEditRow * 2);
    WriteSongByte(0, cell, value);
}
