extern unsigned char wClipboardType;
extern unsigned char wSelLeft;
extern unsigned char wSelTop;
extern char wTableCol;
extern char wTableRow;
extern unsigned char MapColWidthTable[];
extern unsigned char MapColXTable[];
extern unsigned char hGameboyType;
extern void ComparePtrBytes(unsigned char *a, unsigned char *b) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y,
                          unsigned char width, unsigned char palette) nonbanked;

void TableUpdateScreen(void) nonbanked {
    unsigned char x, y, left, top, right, bottom;
    if (wClipboardType != 5)
        return;
    left = wSelLeft;
    right = wTableCol;
    ComparePtrBytes(&left, &right);
    right = (unsigned char)((char)right + 1);
    top = wSelTop;
    bottom = wTableRow;
    ComparePtrBytes(&top, &bottom);
    bottom = (unsigned char)((char)bottom + 1);

    for (x = left ? left - 1 : 0; x < (right == 6 ? 6 : right + 1); ++x)
        for (y = top ? top - 1 : 0; y < (bottom == 16 ? 16 : bottom + 1); ++y)
            if (!(x >= left && x < right && y >= top && y < bottom))
                DrawTextField(MapColXTable[x], y + 2, MapColWidthTable[x],
                              x ? 1 - (x & 1) : 0);
    for (x = left; x < right; ++x)
        for (y = top; y < bottom; ++y)
            DrawTextField(MapColXTable[x], y + 2, MapColWidthTable[x],
                          hGameboyType ? 3 : 2);
}
