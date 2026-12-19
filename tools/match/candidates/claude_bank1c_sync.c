/* Bank 1C serial-sync helpers for song transfer. */
extern unsigned char wSyncState, wSyncRxByte, wSyncTxByte;
extern unsigned char hGameboyType;
extern volatile sfr unsigned char rSC;
extern unsigned char joypad(void) nonbanked;
extern void delay(unsigned int ticks) nonbanked;
extern void SendSyncByte(void) nonbanked;
extern void SendSyncHandshake(void) nonbanked;
extern void DebugTrap(void) nonbanked;

/* $72EE: wait for a received byte (or a key press), store it, re-arm. */
void SyncTransferByte(unsigned char *out) nonbanked {
    while (wSyncState == 2 && joypad() == 0)
        ;
    *out = wSyncRxByte;
    SendSyncHandshake();
}
