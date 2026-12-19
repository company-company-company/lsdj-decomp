extern unsigned char wHelpOpenEntry;
extern void ClearBgTilemap(void) nonbanked;
extern void DrawHelpScreen(void) nonbanked;

void ProjHelpReset(void) nonbanked {
    wHelpOpenEntry = 0;
    ClearBgTilemap();
    DrawHelpScreen();
}
