extern volatile unsigned char wRedrawPending;
extern volatile unsigned char wSynthRenderActive;
extern volatile unsigned char wSynthRenderIdx;
extern volatile unsigned char wPlayMode;
extern volatile unsigned char wSyncMode;
extern volatile unsigned char wSyncTick;
extern volatile unsigned char wIdleFrames;
extern volatile unsigned char wWorkTimeTicks;
extern volatile unsigned char wIdleHalt;
extern volatile unsigned char wButtons;
extern volatile unsigned char wSyncSerialIeMask;
extern volatile unsigned char romBank;
extern void RenderSynthWave(void) nonbanked;
extern unsigned char ProcessInput(void) nonbanked;
extern void ScreenUpdateDispatch(void) nonbanked;
extern unsigned char AnyChanFlagSet(void) nonbanked;
extern void UiSetPlayMode(void) nonbanked;
extern void UiReadSongProp(void) nonbanked;
extern unsigned char UiShowMessage(void) nonbanked;
extern void UiUpdateMessage(void) nonbanked;
extern unsigned char joypad(void) nonbanked;
extern void WaitInterrupt(void) nonbanked;
extern void SetInterruptEnable(unsigned char mask) nonbanked;
extern volatile sfr unsigned char hCurrentBank;

/* Startup saves BC before falling through to this loop. */
void MainLoop(void) nonbanked {
    for (;;) {
        if (!wRedrawPending) {
            if (wSynthRenderActive) {
                hCurrentBank = 0x1d;
                romBank = 0x1d;
                RenderSynthWave();
                if (++wSynthRenderIdx == 16)
                    wSynthRenderActive = 0;
            }
            continue;
        }
        wRedrawPending--;
        if (!ProcessInput() || wPlayMode || wSyncMode == 6 || wSyncTick != 0xff)
            wIdleFrames = 0;
        ScreenUpdateDispatch();
        if (AnyChanFlagSet())
            wIdleFrames = 0;
        hCurrentBank = 1;
        romBank = 1;
        UiSetPlayMode();
        if (wWorkTimeTicks) {
            wWorkTimeTicks--;
            wIdleFrames = 0;
            UiReadSongProp();
        }
        if (UiShowMessage())
            wIdleFrames = 0;
        if (!wRedrawPending)
            UiUpdateMessage();
        else
            wIdleFrames = 0;
        if (++wIdleFrames > 7) {
            wIdleHalt = 1;
            SetInterruptEnable(0x19);
            while (wIdleHalt && wButtons == joypad())
                WaitInterrupt();
            wIdleHalt = 0;
            wIdleFrames = 0;
            if (!wPlayMode)
                SetInterruptEnable(wSyncSerialIeMask | 1);
        }
    }
}

/* SDCC entry rule for a translation unit consisting only of a frameless,
   argument-free, non-returning loop. The caller's BC is never needed.
   Omit its save at loop entry. The compiler's unreachable return sequence
   stays intact. Startup already saved BC before falling through here.
   Do not use this rule for a function with a return path or stack arguments.
replace {
___%1:
_%2:
push bc
} by {
___%1:
_%2:
}
*/
