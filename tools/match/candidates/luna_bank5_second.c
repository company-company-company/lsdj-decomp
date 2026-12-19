extern unsigned char CursorMode;
extern void FarCall(unsigned char bank, unsigned int address) nonbanked;
extern void RestoreSelectionState(void);

void MapCancelSelection(void) nonbanked {
    if (CursorMode == 4) FarCall(5, (unsigned int)RestoreSelectionState);
}
