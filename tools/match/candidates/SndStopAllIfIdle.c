extern unsigned char SndAnyChannelActive(void) nonbanked;
extern void SndUpdateRetrig(void) nonbanked;
extern void SndStartChannels(void) nonbanked;

void SndStopAllIfIdle(void) nonbanked {
    if (SndAnyChannelActive())
        SndUpdateRetrig();
    else
        SndStartChannels();
}
