extern unsigned char wTableRow, wTableCol, wCursorMode;
extern const unsigned char MapColXTable[], MapColWidthTable[], MapColFlagTable[];
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;

void TableColumnLookup(void) nonbanked {
    unsigned char x, y, end;

    y = wTableRow + 2;
    if (wCursorMode == 4)
        return;
    end = MapColXTable[wTableCol] + MapColWidthTable[wTableCol];
    for (x = MapColXTable[wTableCol]; x < end; ++x)
        DrawTextField(x, y, 1, MapColFlagTable[wTableCol]);
}
