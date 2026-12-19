extern unsigned char wCursorMode;
extern unsigned char wClipboardType;
extern unsigned char wCurrentScreen;
extern unsigned char wSelLeft;
extern unsigned char wSelTop;
extern unsigned char wSelRight;
extern unsigned char wSelBottom;
extern unsigned char wSavedCursorMode;
extern unsigned char wSavedClipType;
extern unsigned char wSavedSelLeft;
extern unsigned char wSavedSelTop;
extern unsigned char wSavedSelRight;
extern unsigned char wSavedSelBottom;

void SaveSelectionState(void) nonbanked {
    wSavedCursorMode = wCursorMode;
    wSavedClipType = wClipboardType;
    wSavedSelLeft = wSelLeft;
    wSavedSelTop = wSelTop;
    wSavedSelRight = wSelRight;
    wSavedSelBottom = wSelBottom;
    wCursorMode = 4;
    wClipboardType = wCurrentScreen;
}
