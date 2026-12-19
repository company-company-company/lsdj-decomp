extern unsigned char wCurrentScreen;
extern unsigned char wChanActive[];
extern void PositionWavSprites(void) nonbanked;
extern void ClearSprites012(void) nonbanked;
extern void ClearMarkerSprites(void) nonbanked;

void ResetScreenSprites(void) nonbanked {
    if (wCurrentScreen != 7 && wCurrentScreen != 8
        && wCurrentScreen != 9 && wCurrentScreen != 0x0d
        && wCurrentScreen != 0x0e && wChanActive[2])
        PositionWavSprites();
    else
        ClearSprites012();
    ClearMarkerSprites();
}
