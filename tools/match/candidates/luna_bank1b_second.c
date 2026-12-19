extern unsigned char wProjCursor;
extern unsigned char wSramFsFlag;
extern unsigned char ProjFieldTiles[];

unsigned char ProjCalcFieldTile(void) nonbanked {
    unsigned char tile;
    unsigned char special;

    tile = ProjFieldTiles[wProjCursor];
    special = (wProjCursor == 0x0b);
    tile += (wSramFsFlag && special) ? 2 : 0;
    return tile;
}
