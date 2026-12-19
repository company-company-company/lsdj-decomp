/* Bank 6: draw the sample name for one word/chain cell. */

extern volatile unsigned char wWordClipCell0[];
extern char wSampleNoteString[];
extern unsigned char ModU8(unsigned char value, unsigned char divisor) nonbanked;
extern unsigned char ChainScaleValue(unsigned char value) nonbanked;
extern void ReadKitSampleName(unsigned char note, unsigned char sample) nonbanked;
extern void DrawString(char *text) nonbanked;

void DrawSampleNameCell(unsigned char cell) nonbanked {
    unsigned char quotient;
    unsigned char remainder;

    wWordClipCell0[0] = cell;
    cell--;
    quotient = ModU8(cell, 15);
    remainder = cell;
    quotient++;
    remainder = ChainScaleValue(remainder);
    ReadKitSampleName(remainder, quotient);
    DrawString(wSampleNoteString);
}
