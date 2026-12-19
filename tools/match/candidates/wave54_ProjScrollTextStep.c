/* Average up to eight tap intervals and clamp the resulting tempo to a byte. */
extern unsigned char wProjScrollCount, wProjScrollBuf[8], wWorkClockSubFrame, wTempo;
/* The runtime copy runs low to high, including for overlapping ranges. */
extern void CopyForward(void *dest, const void *src, unsigned int size) nonbanked;
extern unsigned int DivU16(unsigned int numerator, unsigned int denominator) nonbanked;

void ProjScrollTextStep(void) nonbanked {
    unsigned int sum = 0;
    unsigned char i;
    unsigned int tempo;
    if (wProjScrollCount == 0xff || wWorkClockSubFrame == 0x80) {
        wProjScrollCount = 0;
        wWorkClockSubFrame = 0;
        return;
    }
    if (wProjScrollCount == 8) {
        CopyForward(wProjScrollBuf, wProjScrollBuf + 1, 7);
        --wProjScrollCount;
    }
    wProjScrollBuf[wProjScrollCount] = wWorkClockSubFrame;
    wWorkClockSubFrame = 0;
    if (++wProjScrollCount < 3)
        return;
    for (i = 0; i < wProjScrollCount; ++i)
        sum += wProjScrollBuf[i];
    sum <<= 3;
    sum = DivU16(sum, wProjScrollCount);
    sum = DivU16(0x6ffe, sum);
    if (sum <= 255u)
        tempo = sum;
    else
        tempo = 255;
    wTempo = tempo;
}
