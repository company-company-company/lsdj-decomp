extern unsigned char wSyncTick;
extern void SendSyncHandshake(void) nonbanked;
extern unsigned char wSyncSerialIeMask, wSyncSendGate;
extern volatile sfr unsigned char rIE;
extern void SetInterruptEnable(unsigned char mask) nonbanked;

void SyncSetRecvMode(void) nonbanked {
    wSyncSerialIeMask = 8;
    wSyncSendGate = 0;
    SetInterruptEnable((rIE & 4) | 9);
    wSyncTick = 0xff;
    SendSyncHandshake();
}
