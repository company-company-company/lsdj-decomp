extern unsigned char wChanNextSongRow[], wChanRowQueue[], wRetrigStep[], wRetrigPending[];
extern unsigned char wSongRow, wCurrentScreen, wChain, wChainRow, wPlayRestartPending;
extern volatile sfr unsigned char hSoundCh;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern void SndStartChanFromRow(void) nonbanked;

void SndCheckRetrigState(unsigned char channel) nonbanked {
    unsigned char i = channel, row;
    if (wSongRow == wChanNextSongRow[i]) {
        if (wCurrentScreen == 3 || wCurrentScreen == 1) {
            row = wChainRow;
            if (SndGetChainPhrase(wChain, row) == 0xff)
                return;
            wChanRowQueue[i] = (signed char)wChainRow;
        } else {
            wChanRowQueue[i] = 0;
        }
        wRetrigStep[i] = 1;
    } else {
        wChanNextSongRow[i] = wSongRow;
        wRetrigStep[i] = 0;
    }
    wRetrigPending[i] = 0;
    if (wPlayRestartPending) {
        hSoundCh = i;
        SndStartChanFromRow();
        i = hSoundCh;
        wRetrigPending[i] = 0;
        wChanNextSongRow[i] = 0xff;
    }
}
