extern unsigned char wSyncSerialIeMask, wSyncSendGate;
extern volatile sfr unsigned char rIE;
extern void SetInterruptEnable(unsigned char mask) nonbanked;

void SyncSetSendMode(void) nonbanked {
    wSyncSerialIeMask = 0;
    wSyncSendGate = 1;
    SetInterruptEnable((rIE & 4) | 1);
}
