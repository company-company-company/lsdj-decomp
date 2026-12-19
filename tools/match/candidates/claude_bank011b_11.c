/* Banks 01 + 1B: core UI / project screen helpers (LSDJ 9.4.2). */

extern volatile sfr unsigned char hGameboyType;
extern unsigned char wFont;
extern unsigned char wColorSet;
extern char FontNames[];
extern char ColorSetNames[];
extern unsigned char MulU8(unsigned char a, unsigned char b) nonbanked;
extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;

void DrawFontColorFields(void) nonbanked {
    char *names;
    DrawString(FontNames + MulU8(wFont, 5));
    DrawStringIndexed('/');
    names = ColorSetNames + MulU8(hGameboyType, 35);
    DrawString(names + MulU8(wColorSet, 5));
}
