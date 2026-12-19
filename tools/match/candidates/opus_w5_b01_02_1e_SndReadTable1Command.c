extern sfr unsigned char hSoundCh;
extern unsigned char wChanTable[];
extern unsigned char SndClearVoicePairs(unsigned char dest, unsigned char src) nonbanked;

unsigned char SndReadTable1Command(void) nonbanked {
    return SndClearVoicePairs(4, wChanTable[hSoundCh] + 4);
}
