extern unsigned char wMapCol;
extern void MapCancelSelection(void) nonbanked;
extern void MapEnterScreen(void) nonbanked;
extern void MapStartTransition(unsigned char direction) nonbanked;
extern void MapUpdateTopRow(void) nonbanked;
extern void DebugTrap(void) nonbanked;

void MapMoveLeft(void) nonbanked {
    MapCancelSelection();
    --wMapCol;
    if (wMapCol == 0xff) DebugTrap();
    MapEnterScreen();
    MapStartTransition(4);
    MapUpdateTopRow();
}
