extern unsigned char wSyncMode;
extern unsigned char wSyncRun;
extern unsigned char wLiveStartCol;
extern unsigned char wSyncRxByte;
extern unsigned char wSyncRxPos;
extern unsigned char wPlayMode;
extern unsigned char wSyncHandshake;
extern volatile sfr unsigned char hCurrentBank;
extern volatile unsigned char romBank;
extern void EnableSerialSync(void) nonbanked;
extern void SendSyncHandshake(void) nonbanked;
extern void SendByteStep(void) nonbanked;

void ProcessSyncByte(void) nonbanked {
    unsigned char saved;

    if (wSyncMode == 1 && !wSyncRun && wLiveStartCol == 0xff) {
        if (wSyncRxByte < 0xfd) {
            wSyncRxPos = wSyncRxByte;
        } else if (wPlayMode) {
            if (wSyncHandshake) {
                if (wSyncRxByte > 0xfd) {
                    SendSyncHandshake();
                    return;
                }
                wSyncHandshake = 0;
            }
        } else if (wSyncRxByte == 0xfe) {
            saved = hCurrentBank;
            hCurrentBank = 0x1c;
            romBank = 0x1c;
            EnableSerialSync();
            hCurrentBank = saved;
            romBank = saved;
            return;
        }
        SendSyncHandshake();
    }
    SendByteStep();
}
