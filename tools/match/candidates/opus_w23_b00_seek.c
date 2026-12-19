extern unsigned char wSyncMode;
extern unsigned char wSyncRxPos;
extern unsigned char wSyncStartRow;
extern unsigned char wChanActive[];
extern unsigned char wChanSongRow[];
extern unsigned char wChanChainRow[];
extern unsigned char wChanPhrase[];
extern unsigned char wChanChain[];
extern unsigned char wPlayMode;
extern void SndResetFxState(void) nonbanked;
extern unsigned char ReadSeqByteRaw(unsigned char channel, unsigned char row) nonbanked;
extern unsigned char ReadChainByte(unsigned char chain, unsigned char field) nonbanked;

void SyncSeekSongPos(void) nonbanked {
    unsigned char channel, row, chain;

    SndResetFxState();
    for (channel = 0; channel < 4; channel++) {
        row = wSyncMode == 1 ? wSyncRxPos : wSyncStartRow;
        chain = ReadSeqByteRaw(channel, row);
        while (row && (chain & 0x80)) {
            row--;
            chain = ReadSeqByteRaw(channel, row);
        }
        if (chain & 0x80) {
            wChanActive[channel] = 0;
        } else {
            wChanSongRow[channel] = row;
            wChanChainRow[channel] = 0xff;
            wChanPhrase[channel] = ReadChainByte(chain, 0);
            if (wChanPhrase[channel] == 0xff) {
                wChanActive[channel] = 0;
            } else {
                wChanChain[channel] = chain;
                wChanActive[channel] = 1;
            }
        }
    }
    wPlayMode = 4;
}
