extern unsigned char MapRow;
extern unsigned char MapCol;
extern unsigned char MapProjectCol;
extern unsigned char MapSynthCol;

void MapUpdateTopRow(void) nonbanked {
    if (MapRow != 1) return;
    if (MapCol) {
        if (MapCol > 2) {
            MapProjectCol = 2;
            MapSynthCol = 3;
        } else {
            MapProjectCol = 1;
            MapSynthCol = 2;
        }
    } else {
        MapProjectCol = 0;
        MapSynthCol = 2;
    }
}
