extern sfr unsigned char hSoundCh;
extern unsigned char wKitNoteNibbleMask, wPlayRestartPending, wPlayMode, wSongCol;
extern unsigned char wPhrase, wLiveStartCol, wPhraseRow, wTableHopDone;
extern unsigned char *wPtrPhraseRow, *wPtrPhrase;
extern unsigned char *wChanInstrPtr[], *wPhraseCmdPtr[], *wPhraseCmdValPtr[];
extern unsigned char wChanCmdVal[], wChanDelayTicks[], wChanGrooveTicks[], wChanNoteTrigger[];
extern unsigned char SndReadChanState55AE(void) nonbanked;
extern unsigned char SndReadChainEnd(void) nonbanked;
extern void SndAdvanceTableCursor(void) nonbanked;
extern void SndAdvanceChainRow(void) nonbanked;
extern void SndChanStateMachine(void) nonbanked;
extern void SndSplitPhraseNibbles(void) nonbanked;
extern unsigned char SndReadPhraseCmd(void) nonbanked;
extern unsigned char SndAdvanceChanPos(void) nonbanked;
extern unsigned char SndBank0Call5074(void) nonbanked;
extern void SndAdvanceGroove(void) nonbanked;
extern void SndMaskLow5(unsigned char groove) nonbanked;
extern void SndAdvanceGrooveCursor(void) nonbanked;

void SndUpdateChannel(void) nonbanked {
    unsigned char cmd, result, chance, delay, channel;
    if (SndReadChanState55AE())
        return;
    if (!SndReadChainEnd())
        return;
    wKitNoteNibbleMask = 0xff;
    SndAdvanceTableCursor();
    if (*wPtrPhraseRow == 16 || wPlayRestartPending) {
        *wPtrPhraseRow = 0;
        if (wPlayMode == 3 || wPlayMode == 4) {
            SndAdvanceChainRow();
            SndChanStateMachine();
        } else {
            if (wSongCol == hSoundCh)
                *wPtrPhrase = wPhrase;
            SndSplitPhraseNibbles();
            if (wLiveStartCol == hSoundCh) {
                wChanInstrPtr[hSoundCh] = wChanInstrPtr[hSoundCh] + (unsigned int)wPhraseRow;
                wPhraseCmdPtr[hSoundCh] = wPhraseCmdPtr[hSoundCh] + (unsigned int)wPhraseRow;
                wPhraseCmdValPtr[hSoundCh] = wPhraseCmdValPtr[hSoundCh] + (unsigned int)wPhraseRow;
            }
        }
    }
    wTableHopDone = 0;
    for (;;) {
        cmd = SndReadPhraseCmd();
        switch (cmd) {
        case 0:
            break;
        case 8:
            result = SndAdvanceChanPos();
            if (result == 1)
                continue;
            if (result == 2)
                return;
            break;
        case 2:
            chance = wChanCmdVal[hSoundCh];
            if ((chance >> 4) <= SndBank0Call5074())
                wKitNoteNibbleMask = 15;
            if ((chance & 15) <= SndBank0Call5074())
                wKitNoteNibbleMask &= 0xf0;
            if (!wKitNoteNibbleMask) {
                SndAdvanceGroove();
                wChanNoteTrigger[hSoundCh] = 0;
                return;
            }
            break;
        case 4:
            delay = wChanCmdVal[hSoundCh];
            if (delay) {
                wChanDelayTicks[hSoundCh] += delay;
                channel = hSoundCh;
                wChanGrooveTicks[channel] = delay;
                wChanNoteTrigger[channel] = 0;
                return;
            }
            break;
        case 7:
            SndMaskLow5(wChanCmdVal[hSoundCh]);
            break;
        }
        break;
    }
    SndAdvanceGrooveCursor();
}
