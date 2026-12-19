/* The pointer into the next bin and the current bin's sum share a
   scratch word. The pointer expires before the current bin is read. */
extern unsigned int *wSynthBufPtr;
extern unsigned int wBinSum;
extern unsigned int wSynthRenderState;
extern unsigned char wSynthFilterCutoff;
extern unsigned char wSynthFilterType;
extern unsigned char wSynthWaveScratch[32];
extern unsigned int wSynthBufA[32], wSynthBufB[32];
extern unsigned char SynthWrapIndex32(unsigned char index) nonbanked;
extern void MemSet(void *dst, unsigned char value, unsigned int length) nonbanked;

void ClearSynthWaveBufs(void) nonbanked {
    unsigned int phase = 0;
    unsigned char step = -(wSynthFilterCutoff + (wSynthFilterCutoff >> 5));
    unsigned char i, bin;
    unsigned int weight, sample, sum, count;
    unsigned char next;

    MemSet(wSynthBufA, 0, sizeof(wSynthBufA));
    MemSet(wSynthBufB, 0, sizeof(wSynthBufB));
    for (i = 0; i < 32; ++i) {
        bin = phase >> 8;
        weight = (unsigned char)phase;
        sample = wSynthWaveScratch[SynthWrapIndex32(i)];
        /* Split each sample between adjacent bins by its fractional phase. */
        next = (bin + 1) & 31;
        wSynthBufPtr = &wSynthBufA[next];
        wSynthRenderState = *wSynthBufPtr;
        wSynthRenderState += sample * weight;
        *wSynthBufPtr = wSynthRenderState;
        wSynthRenderState = wSynthBufB[next];
        wSynthRenderState += weight;
        wSynthBufB[next] = wSynthRenderState;
        weight = 256 - weight;
        wBinSum = wSynthBufA[bin];
        wSynthBufA[bin] = wBinSum + sample * weight;
        wSynthBufB[bin] += weight;
        if (wSynthFilterType == 0 || i < 15) phase += step;
        else phase += 512 - step;
    }
    for (i = 0; i < 32; ++i) {
        sum = wSynthBufA[i];
        count = wSynthBufB[i];
        if (wSynthFilterType == 0 && ((count - 256u) & 0x8000u)) {
            sum += (256 - count) << 3;
            count = 256;
        }
        wSynthWaveScratch[SynthWrapIndex32(i)] = sum / count;
    }
}

/* Coalesce a word sum with the dead stack operand of the addition.
   The accumulator in WRAM is overwritten before its next use, and the
   output pointer addresses a different object. The byte following the
   product slot is the scaled index, one INC from the high byte.
replace {
ld hl,#%1 + 0
ld e,(hl)
inc hl
ld d,(hl)
lda hl,%2
ld a,(hl+)
ld h,(hl)
ld l,a
add hl,de
ld a,l
ld d,h
ld hl,#%1 + 0
ld (hl+),a
ld (hl),d
ld hl,#%3 + 0
ld e,(hl)
inc hl
ld d,(hl)
ld hl,#%1 + 0
ld a,(hl)
ld (de),a
inc de
inc hl
ld a,(hl)
ld (de),a
ld de,#%4 + 0
lda hl,%5
ld l,(hl)
} by {
ld hl,#%1 + 0
ld e,(hl)
inc hl
ld d,(hl)
lda hl,%2
ld a,(hl+)
ld h,(hl)
ld l,a
add hl,de
ld a,l
ld d,h
lda hl,%2
ld (hl+),a
ld (hl),d
ld hl,#%3 + 0
ld e,(hl)
inc hl
ld d,(hl)
lda hl,%2
ld a,(hl)
ld (de),a
inc de
inc hl
ld a,(hl)
ld (de),a
ld de,#%4 + 0
inc hl
ld l,(hl)
}
*/

/* Allocate the second scaled index in the low byte of the now-dead
   scratch word. The paired reload below is its only remaining use.
   The multiply helper does not touch this private WRAM.
replace {
inc hl
inc hl
ld a,(hl)
add a,a
lda hl,%1
ld (hl),a
ld de,#%2 + 0
ld l,(hl)
} by {
inc hl
inc hl
ld a,(hl)
add a,a
ld hl,#_wSynthRenderState + 0
ld (hl),a
ld de,#%2 + 0
ld l,a
}
*/

/* Reload the shared index after writing the weighted sample.
replace {
ld (de),a
inc de
inc hl
ld a,(hl)
ld (de),a
ld de,#%1 + 0
lda hl,%2
ld l,(hl)
} by {
ld (de),a
inc de
inc hl
ld a,(hl)
ld (de),a
ld de,#%1 + 0
ld hl,#_wSynthRenderState + 0
ld l,(hl)
}
*/
