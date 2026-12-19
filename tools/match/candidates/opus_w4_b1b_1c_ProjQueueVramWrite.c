extern volatile unsigned char wRedrawPending;
extern unsigned int wVramCursor;
extern void ProjCommitVram(void) nonbanked;

void ProjQueueVramWrite(void) nonbanked {
    while (wRedrawPending < 6) {}
    wVramCursor = 0x9846;
    ProjCommitVram();
}
