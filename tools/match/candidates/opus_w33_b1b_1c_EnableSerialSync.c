/* Bank 1C $7310: receive a clipboard selection over the link cable. */
extern unsigned char wCursorMode, wSyncXferActive, wClipboardType;
extern unsigned char wSelLeft, wSelTop, wSelRight, wSelBottom;
extern unsigned char wClipboardBuf[];
extern void SetInterruptEnable(unsigned char mask) nonbanked;
extern void SendSyncHandshake(void) nonbanked;
extern void SyncSetRecvMode(void) nonbanked;
extern void SyncTransferByte(unsigned char *out) nonbanked;

void EnableSerialSync(void) nonbanked {
    unsigned char x;
    unsigned char y;
    wCursorMode = 1;
    wSyncXferActive = 1;
    SetInterruptEnable(0x08);
    SendSyncHandshake();
    SyncTransferByte(&wClipboardType);
    SyncTransferByte(&wSelLeft);
    SyncTransferByte(&wSelTop);
    SyncTransferByte(&wSelRight);
    SyncTransferByte(&wSelBottom);
    if (wSelLeft < wSelRight && wSelTop < wSelBottom && wSelRight <= 6 && wSelBottom <= 0x2a) {
        for (x = wSelLeft; x < wSelRight; x++) {
            for (y = wSelTop; y < wSelBottom; ++y) {
                SyncTransferByte(wClipboardBuf + (unsigned char)(x * 42) + y);
            }
        }
        wCursorMode = 2;
    }
    SyncSetRecvMode();
    wSyncXferActive = 0;
}
