extern unsigned char wPlayChanFirst, wPlayChanLast;
extern unsigned char wChanNextSongRow[], wChanActive[], wRetrigPending[], wRetrigStep[];
extern void SndCheckChanMode(void) nonbanked;

void SndAdvanceRetrig(void) nonbanked {
    unsigned char i;
    SndCheckChanMode();
    for (i = wPlayChanFirst; i <= wPlayChanLast; ++i) {
        if (wChanNextSongRow[i] != 0xff)
            wChanNextSongRow[i] = 0xff;
        if (wChanActive[i]) {
            if (!wRetrigPending[i]) {
                wRetrigPending[i] = 1;
                wRetrigStep[i] = 0;
            } else {
                wRetrigStep[i] = 1;
            }
        }
    }
}
