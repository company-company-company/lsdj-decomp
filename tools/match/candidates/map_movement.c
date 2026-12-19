/* Map cursor moves cancel selection before entering the destination screen. */
extern unsigned char wMapCol;
extern unsigned char wMapRow;
extern void MapCancelSelection(void) nonbanked;
extern void MapEnterScreen(void) nonbanked;
extern void MapStartTransition(unsigned char direction) nonbanked;
extern void MapUpdateTopRow(void) nonbanked;
extern void DebugTrap(void) nonbanked;

void MapMoveRight(void) nonbanked {
    MapCancelSelection();
    ++wMapCol;
    MapEnterScreen();
    MapStartTransition(2);
    MapUpdateTopRow();
}
