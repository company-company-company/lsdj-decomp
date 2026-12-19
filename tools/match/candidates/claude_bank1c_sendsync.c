/* Bank 1C serial-sync helpers for song transfer. */
extern unsigned char wSyncState, wSyncRxByte, wSyncTxByte;
extern unsigned char hGameboyType;
extern volatile sfr unsigned char rSC;
extern unsigned char joypad(void) nonbanked;
extern void delay(unsigned int ticks) nonbanked;
extern void SendSyncByte(void) nonbanked;
extern void SendSyncHandshake(void) nonbanked;
extern void DebugTrap(void) nonbanked;

/* $719C: transmit one byte as master, then wait for the slave. */
void FileSendSyncByte(unsigned char value) nonbanked {
    if ((rSC & 0x81) == 0x81)
        DebugTrap();
    wSyncTxByte = value;
    SendSyncByte();
    delay(hGameboyType ? 6 : 3);
}
