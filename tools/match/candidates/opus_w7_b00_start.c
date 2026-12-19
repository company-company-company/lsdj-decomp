extern unsigned char wSyncMode;
extern unsigned char wSyncTick;
extern unsigned char wSyncRun;
extern unsigned char wSyncHandshake;
extern void SyncSetSendMode(void) nonbanked;
extern void SendSyncHandshake(void) nonbanked;

void SyncStartTransport(void) nonbanked {
    unsigned char lsdj = wSyncMode == 1;

    if (!lsdj && wSyncMode != 3)
        return;

    if (lsdj && wSyncTick == 0xff) {
        wSyncRun = 1;
        SyncSetSendMode();
    } else {
        wSyncHandshake = 1;
        SendSyncHandshake();
    }
}
