extern void ReadKitName(unsigned char kit) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawString(char *text) nonbanked;
extern char wSampleNoteString[];

void DrawKitNameField(unsigned char kit) nonbanked {
    ReadKitName(kit);
    DrawHexByte(kit + 1);
    DrawStringTile20();
    DrawString(wSampleNoteString);
}
