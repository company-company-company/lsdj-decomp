extern volatile unsigned char wKbdQueueHead;
extern unsigned char wLinkQueueHead;
extern unsigned char wLinkQueueBuf[];

unsigned char SongDequeueByte(void) nonbanked {
    unsigned char value;
    while (!wKbdQueueHead) {}
    wKbdQueueHead--;
    value = wLinkQueueBuf[wLinkQueueHead++];
    wLinkQueueHead &= 0x0f;
    return value;
}
