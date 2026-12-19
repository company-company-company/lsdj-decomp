extern unsigned char wMapRow;
extern void MapCancelSelection(void) nonbanked;
extern void MapEnterScreen(void) nonbanked;
extern void MapStartTransition(unsigned char direction) nonbanked;
extern void DebugTrap(void) nonbanked;

void MapMoveUp(void) nonbanked {
    MapCancelSelection();
    --wMapRow;
    if (wMapRow == 0xff) DebugTrap();
    MapEnterScreen();
    MapStartTransition(1);
}
