extern unsigned char wPlayChanFirst, wPlayChanLast;
extern void SndCheckChanMode(void) nonbanked;
extern void SndCheckRetrigState(unsigned char channel) nonbanked;

void SndUpdateRetrig(void) nonbanked {
    unsigned char channel;
    SndCheckChanMode();
    for (channel = wPlayChanFirst; channel <= wPlayChanLast; ++channel)
        SndCheckRetrigState(channel);
}
