extern unsigned char wCursorMode, wSyncXferActive, wClipboardType;
extern unsigned char wSelLeft, wSelTop, wSelRight, wSelBottom;
extern unsigned char wPlayMode, wSyncMode, wClipboardBuf[];
extern void DebugTrap(void) nonbanked;
extern void SetInterruptEnable(unsigned char mask) nonbanked;
extern void FileSendSyncByte(unsigned char value) nonbanked;
extern void SyncSetRecvMode(void) nonbanked;

void CopySelection(void) nonbanked {
    unsigned char x, y;
    unsigned char *column;
    if (wCursorMode != 2) DebugTrap();
    if (wSelLeft >= wSelRight) DebugTrap();
    if (wSelTop >= wSelBottom) DebugTrap();
    if (wSelRight > 6) DebugTrap();
    if (wSelBottom > 42) DebugTrap();
    if (wPlayMode || wSyncMode != 1)
        return;

    wSyncXferActive = 1;
    SetInterruptEnable(0);
    FileSendSyncByte(0xfe);
    FileSendSyncByte(wClipboardType);
    FileSendSyncByte(wSelLeft);
    FileSendSyncByte(wSelTop);
    FileSendSyncByte(wSelRight);
    FileSendSyncByte(wSelBottom);
    for (x = wSelLeft; x < wSelRight; ++x) {
        y = wSelTop;
        column = wClipboardBuf + (unsigned char)(x * 42);
        while (y < wSelBottom) {
            FileSendSyncByte(column[y]);
            ++y;
        }
    }
    SyncSetRecvMode();
    wSyncXferActive = 0;
}
