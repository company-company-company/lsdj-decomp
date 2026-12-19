extern sfr unsigned char hSoundCh;
extern unsigned char wFxChannel, wSpeechWord, wChanSlideNoteSrc[], wChanCmdStep[];
extern unsigned int wChanPitchCur[];
extern unsigned char wEnvNode1Pu1[], wEnvNode1Pu2[], wEnvNode1Noi[];
extern unsigned char wChanEnvVolOffset[], wChanTableActive[], wChanTable[], wChanTableLatch[];
extern unsigned char wChanTableRow1[], wChanGrooveRow[], wChanNoteCountdown[], wChanTableFresh[];
extern unsigned char wChanNoteLatch[], wNoiseNoteLatch, wSndUpdateFlags, wKitVoicesActive;
extern unsigned char wFxRetrigTimer[], wChanFxSlots[], wFxSlotEnvTimer[];
extern void SndFxParsePitchVal(unsigned char *env) nonbanked;
extern void SndTableEnvDispatch(unsigned char delta) nonbanked;
extern void ReadTableEnvelope(void) nonbanked;
extern void ReadTableTranspose(void) nonbanked;
extern void TriggerNote(void) nonbanked;
extern void SndSetKitParams(void) nonbanked;

void SndResetPitchState(void) nonbanked {
    unsigned char channel, ticks;
    hSoundCh = wFxChannel & 3;
    if (!wSpeechWord || hSoundCh != 2) {
        switch (hSoundCh) {
        case 0:
            if (wChanSlideNoteSrc[0]) {
                wChanPitchCur[0] = 0x8000;
                wChanCmdStep[0] = 1;
            }
            SndFxParsePitchVal(wEnvNode1Pu1);
            break;
        case 1:
            if (wChanSlideNoteSrc[1]) {
                wChanPitchCur[1] = 0x8000;
                wChanCmdStep[1] = 1;
            }
            SndFxParsePitchVal(wEnvNode1Pu2);
            break;
        case 2:
            if (wChanSlideNoteSrc[2]) {
                wChanPitchCur[2] = 0x8000;
                wChanCmdStep[2] = 1;
            }
            SndTableEnvDispatch(wChanEnvVolOffset[wFxChannel]);
            break;
        case 3:
            SndFxParsePitchVal(wEnvNode1Noi);
            break;
        }
        if (wFxChannel < 4 && wChanTableActive[hSoundCh]) {
            channel = hSoundCh;
            wChanTable[channel] = wChanTableLatch[channel];
            wChanTableRow1[hSoundCh + 4] = 0xff;
            wChanTableRow1[hSoundCh] = 0xff;
            wChanGrooveRow[hSoundCh + 4] = 0xff;
            wChanNoteCountdown[hSoundCh + 4] = 0;
            ReadTableEnvelope();
            ReadTableTranspose();
            wChanTableFresh[hSoundCh] = 1;
        }
    }
    if (hSoundCh == 3)
        wChanNoteLatch[hSoundCh] = wNoiseNoteLatch;
    TriggerNote();
    if (hSoundCh == 2) {
        wKitVoicesActive = wSndUpdateFlags;
        SndSetKitParams();
    }
    ticks = wFxRetrigTimer[wFxChannel];
    if (ticks == 15)
        wChanFxSlots[wFxChannel] = 0;
    else
        wFxSlotEnvTimer[wFxChannel] = ticks;
}
