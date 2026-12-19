extern volatile sfr unsigned char rSC;
extern unsigned char wAnalogOutTimer, wSyncTxByte, wSyncMode2;
extern void DebugTrap(void) nonbanked;
extern void SendSyncByte(void) nonbanked;

void SyncSendAnalogClock(void) nonbanked {
    if ((rSC & 0x81) == 0x81)
        DebugTrap();
    wSyncTxByte = wAnalogOutTimer < 3 ? 0xff : 0;
    SendSyncByte();
    if (wAnalogOutTimer == 0)
        wAnalogOutTimer = wSyncMode2;
    --wAnalogOutTimer;
}
