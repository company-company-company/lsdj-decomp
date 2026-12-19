extern unsigned char wCurrentScreen, wLiveMode, wSyncMode, wSyncTick, wPlayMode, wSavedScreen;
extern void DebugTrap(void) nonbanked;
extern void SndAdvanceRetrig(void) nonbanked;
extern void StopPlayback(void) nonbanked;

void StopAllPlayback(void) nonbanked {
    if (wCurrentScreen == 4)
        DebugTrap();
    if (wLiveMode) {
        SndAdvanceRetrig();
        return;
    }
    if (wSyncMode == 1 || wSyncMode == 3)
        wSyncTick = 0xff;
    if (wPlayMode && wPlayMode != 4)
        StopPlayback();
    if (wSavedScreen)
        DebugTrap();
    wSavedScreen = wCurrentScreen;
    wCurrentScreen = 4;
    StopPlayback();
    wCurrentScreen = wSavedScreen;
    wSavedScreen = 0;
}
