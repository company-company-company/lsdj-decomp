extern unsigned char wKbdQueueHead;
extern void delay(unsigned int ticks) nonbanked;
extern unsigned char SongDequeueByte(void) nonbanked;
extern void SendSyncHandshake(void) nonbanked;

void KbdReadByte(void) nonbanked {
    delay(10);
    while (wKbdQueueHead) SongDequeueByte();
    SendSyncHandshake();
}
