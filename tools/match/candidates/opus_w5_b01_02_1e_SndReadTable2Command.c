extern sfr unsigned char hSoundCh;
extern unsigned char wChanTable[];
extern unsigned char SndClearVoicePairs(unsigned char dest, unsigned char src) nonbanked;

unsigned char SndReadTable2Command(void) nonbanked {
    return SndClearVoicePairs(5, wChanTable[hSoundCh] + 36);
}
