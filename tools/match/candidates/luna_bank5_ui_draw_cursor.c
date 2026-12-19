extern unsigned char CursorMode;
extern unsigned char GameboyType;
extern signed char TableCol;
extern unsigned char TableRow;
extern unsigned char MapColXTable[6];
extern unsigned char MapColWidthTable[6];
extern unsigned int TableCellAPtr;
extern unsigned int TableCellBPtr;
extern void TableUpdateScreen(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char row,
                          unsigned char width, unsigned char palette) nonbanked;

void TableDrawCursor(void) nonbanked {
    unsigned char palette;
    unsigned char column;
    unsigned char row;

    if (CursorMode == 4) TableUpdateScreen();
    else {
        palette = GameboyType ? 3 : 2;
        column = MapColWidthTable[TableCol];
        row = TableRow + 2;
        DrawTextField(MapColXTable[TableCol], row, column, palette);
    }
    switch (TableCol) {
        case 2:
        case 3:
            TableCellAPtr = 0xb680;
            TableCellBPtr = 0xb880;
            break;
        case 4:
        case 5:
            TableCellAPtr = 0xba80;
            TableCellBPtr = 0xbc80;
            break;
    }
}
