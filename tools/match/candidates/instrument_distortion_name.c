/* Four named distortion modes, with a hexadecimal fallback for other bytes. */
extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern char TxtHard[];
extern char TxtSoft[];
extern char TxtFold[];
extern char TxtWrap[];
extern char TxtDistSuffix3[];

void DrawKitDistName(unsigned char mode) nonbanked {
    switch (mode) {
    case 0xd0: DrawString(TxtHard); break;
    case 0xd1: DrawString(TxtSoft); break;
    case 0xd2: DrawString(TxtFold); break;
    case 0xd3: DrawString(TxtWrap); break;
    default:
        DrawStringIndexed('?');
        DrawHexByte(mode);
        DrawString(TxtDistSuffix3);
        break;
    }
}
