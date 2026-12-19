extern unsigned char wMapRow;
extern void MapCancelSelection(void) nonbanked;
extern void MapEnterScreen(void) nonbanked;
extern void MapStartTransition(unsigned char direction) nonbanked;
extern void DebugTrap(void) nonbanked;

void MapMoveDown(void) nonbanked {
    MapCancelSelection();
    ++wMapRow;
    if (wMapRow == 3) DebugTrap();
    MapEnterScreen();
    MapStartTransition(3);
}
