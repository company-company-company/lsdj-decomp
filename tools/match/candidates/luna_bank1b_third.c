extern unsigned char wProjCursor;
extern unsigned char wProjDrawScratch2;
extern unsigned char ProjFieldX[], ProjFieldY[];
extern unsigned char ProjCalcFieldTile(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;

void ProjDrawSyncField(void) nonbanked {
    unsigned char palette;
    unsigned char y;

    palette = (wProjCursor < 8);
    wProjDrawScratch2 = ProjCalcFieldTile();
    y = ProjFieldY[wProjCursor];
    DrawTextField(ProjFieldX[wProjCursor], y, wProjDrawScratch2, palette);
}
