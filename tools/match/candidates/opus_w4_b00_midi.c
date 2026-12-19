extern volatile unsigned char romBank;
extern volatile sfr unsigned char hCurrentBank;
extern unsigned char wLiveMode;
extern void StopPlayback(void) nonbanked;
extern void SyncTickLSDJ(void) nonbanked;

void SyncTickMidi(void) nonbanked {
    if (wLiveMode)
        SyncTickLSDJ();
    else {
        hCurrentBank = 2;
        romBank = 2;
        StopPlayback();
        StopPlayback();
    }
}
