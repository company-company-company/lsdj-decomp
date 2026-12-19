extern unsigned char GetNextButtons(void) nonbanked;
extern unsigned char hGameboyType;
extern unsigned char wRedrawPending;
extern void ClearBgTilemap(void) nonbanked;
extern void ProjectGfxInit(void) nonbanked;
extern void DrawProjectScreen(void) nonbanked;
extern void MapDrawTopRow(void) nonbanked;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;

void ProjectScreenRefresh(void) nonbanked {
    unsigned char buttons;

    do buttons = GetNextButtons(); while (buttons);
    do buttons = GetNextButtons(); while (!buttons);
    if (hGameboyType) ClearBgTilemap();
    FarCall(1, (unsigned int)ProjectGfxInit);
    DrawProjectScreen();
    FarCall(5, (unsigned int)MapDrawTopRow);
    wRedrawPending = 0;
}
