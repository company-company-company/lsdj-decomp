/* Draw a note name, a raw noise value or a special noise pitch. */

extern char NoteNames[];
extern char TxtChainNoteEmpty[];
extern char NoteNameC5[], NoteNameF5[], NoteNameC6[], NoteNameC7[], NoteNameC8[];
extern char NoteNameHi1[], NoteNameHi2[];

extern void DrawString(char *text) nonbanked;
extern void DrawStringIndexed(unsigned char character) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawTileHexCell(unsigned char value) nonbanked;

void DrawChainCell(unsigned char channel, unsigned char note) nonbanked {
    char *name;

    if (!note) {
        DrawString(TxtChainNoteEmpty);
        return;
    }
    if (channel == 3) {
        unsigned char value = note - 1;

        if (value < 0x3c) {
            DrawHexByte(value);
            DrawStringTile20();
        } else if ((unsigned int)value <= 0x77u) {
            switch (value) {
            default: DrawTileHexCell(value); break;
            case 0x73: DrawString(NoteNameC5); break;
            case 0x74: DrawString(NoteNameF5); break;
            case 0x75: DrawString(NoteNameC6); break;
            case 0x76: DrawString(NoteNameC7); break;
            case 0x77: DrawString(NoteNameC8); break;
            }
        } else {
            DrawString(NoteNameHi1);
        }
    } else if (note <= 0x6c) {
        name = NoteNames + (unsigned int)note * 3;
        DrawStringIndexed(name[0]);
        DrawStringIndexed(name[1]);
        DrawStringIndexed(channel == 2 ? name[2] - 1 : name[2]);
    } else {
        DrawString(NoteNameHi2);
    }
}
