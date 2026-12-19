extern unsigned char wChanActive[];

unsigned char SongChanActiveMask(void) nonbanked {
    return wChanActive[0] || wChanActive[1] || wChanActive[2] || wChanActive[3];
}
