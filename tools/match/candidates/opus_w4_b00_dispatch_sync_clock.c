extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
extern unsigned char wSyncTick;
extern unsigned char wPlayMode;
extern unsigned char wSyncMode;
extern void SyncTickLSDJ(void) nonbanked;
extern void SyncTickMidi(void) nonbanked;

void DispatchSyncClock(void) nonbanked {
    unsigned char saved = hCurrentBank;

    wSyncTick = 0xff;
    if (wPlayMode) {
        if (wSyncMode == 1)
            SyncTickLSDJ();
        else if (wSyncMode == 3)
            SyncTickMidi();
    }
    hCurrentBank = saved;
    romBank = saved;
}
