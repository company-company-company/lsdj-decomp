extern unsigned char wSyncMode;
extern unsigned char wSyncRun;
extern unsigned char wSyncTick;
extern unsigned char wSyncHandshake;
extern unsigned char wAnalogOutTimer;
extern void SyncSetRecvMode(void) nonbanked;

void SyncStopTransport(void) nonbanked {
    switch (wSyncMode) {
    case 1:
    case 3:
        wSyncRun = 0;
        wSyncTick = 0xff;
        wSyncHandshake = 0;
        SyncSetRecvMode();
        break;
    case 7:
        wAnalogOutTimer = 3;
        break;
    }
}
