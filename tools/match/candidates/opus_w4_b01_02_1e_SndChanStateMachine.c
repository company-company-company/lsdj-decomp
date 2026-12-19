extern unsigned char wLiveMode, wRetrigStep[], wChanActive[], wChanRestart[];

void SndChanStateMachine(void) nonbanked {
    if (wLiveMode) {
        if (wRetrigStep[0] && !wChanActive[0]) {
            wRetrigStep[0] = 0;
            wChanRestart[0] = 1;
        }
        if (wRetrigStep[1] && !wChanActive[1]) {
            wRetrigStep[1] = 0;
            wChanRestart[1] = 1;
        }
        if (wRetrigStep[2] && !wChanActive[2]) {
            wRetrigStep[2] = 0;
            wChanRestart[2] = 1;
        }
        if (wRetrigStep[3] && !wChanActive[3]) {
            wRetrigStep[3] = 0;
            wChanRestart[3] = 1;
        }
    }
}
