/* Bank 06 two-letter label + signed byte cell. */

extern char *wChainScratchPtr;
extern char *LabelTable75A6[4];   /* "D ", "F ", "G#", "C " */

extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawByte(unsigned char value) nonbanked;

void DrawTileHexCell(unsigned char value) nonbanked {
    unsigned char level;

    value += 0xc4;
    level = value + 1;
    level >>= 2;
    level += 0xf7;
    if (level & 0x80) {
        DrawStringIndexed(LabelTable75A6[value & 3][0]);
        DrawStringIndexed('-');
        DrawByte(-level);
    } else {
        wChainScratchPtr = LabelTable75A6[value & 3];
        DrawString(wChainScratchPtr);
        DrawByte(level);
    }
}
