extern unsigned char hGameboyType;
extern unsigned char wProjCursor;
extern unsigned char wProjDrawScratch3;
extern unsigned char ProjFieldX[], ProjFieldY[];
extern unsigned char ProjCalcFieldTile(void) nonbanked;
extern void DrawTextField(unsigned char x, unsigned char y, unsigned char width, unsigned char palette) nonbanked;

void ProjDrawSyncFieldHw(void) nonbanked {
    unsigned char palette;
    unsigned char y;

    palette = hGameboyType ? 3 : 2;
    wProjDrawScratch3 = ProjCalcFieldTile();
    y = ProjFieldY[wProjCursor];
    DrawTextField(ProjFieldX[wProjCursor], y,
                  wProjDrawScratch3, palette);
}
