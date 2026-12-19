extern sfr unsigned char hSoundCh;
extern unsigned char wChanNextSongRow[], wChanNoteCountdown[], wChanGrooveRow[];
extern unsigned char wChanTableRow1[], wChanTable[], wChanPhraseRow[], wChanStartFlags[];
extern unsigned char wChanGroove[], wChanSongRow[], wChanChain[], wChanActive[];
extern unsigned char wChanChainRow[], wChanPhrase[];
extern unsigned char ReadSeqByte(unsigned char channel, unsigned char row) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;

void SndStartChanFromRow(void) nonbanked {
    unsigned char i, rowChannel, chainChannel, loopChannel, playChannel;
    if (wChanNextSongRow[hSoundCh] == 0xff)
        return;
    i = hSoundCh;
    wChanNoteCountdown[i] = 0;
    wChanGrooveRow[i] = 0xff;
    wChanTableRow1[i] = 0xff;
    wChanTable[i] = 0xff;
    wChanPhraseRow[i] = 0xff;
    wChanStartFlags[i] = 0;
    wChanNoteCountdown[hSoundCh + 4] = 0;
    wChanGroove[hSoundCh + 4] = 0;
    wChanGrooveRow[hSoundCh + 4] = 0xff;
    wChanTableRow1[hSoundCh + 4] = 0xff;
    rowChannel = hSoundCh;
    wChanSongRow[rowChannel] = wChanNextSongRow[rowChannel];
    chainChannel = hSoundCh;
    wChanChain[chainChannel] = ReadSeqByte(hSoundCh, wChanNextSongRow[chainChannel]);
    while ((wChanChain[hSoundCh] & 0x80) && wChanSongRow[hSoundCh]) {
        --wChanSongRow[hSoundCh];
        loopChannel = hSoundCh;
        wChanChain[loopChannel] = ReadSeqByte(hSoundCh, wChanSongRow[loopChannel]);
    }
    if (wChanChain[hSoundCh] & 0x80) {
        wChanActive[hSoundCh] = 0;
    } else {
        playChannel = hSoundCh;
        wChanActive[playChannel] = 1;
        wChanChainRow[playChannel] = 0xff;
        wChanPhrase[playChannel] = SndGetChainPhrase(wChanChain[playChannel], 0);
    }
}
