/* In the accumulation pass the two render scratch words hold the
   next bin pointer and sample sum. Normalization uses them for the
   dividend and output pointer. */
extern unsigned int wSynthRenderVal;
extern unsigned int *wNextBin;
extern unsigned int wBinSum;
extern unsigned char wSynthFilterCutoff;
extern unsigned char wSynthWaveScratch[32];
extern unsigned char *wSynthRenderPtr;
extern unsigned int wSynthBufA[32], wSynthBufB[32];
extern unsigned char SynthWrapIndex32(unsigned char index) nonbanked;
extern void MemSet(void *dst, unsigned char value, unsigned int length) nonbanked;

void ClearSynthWaveBufs2(void) nonbanked {
    unsigned int phase = 0;
    unsigned char step = -wSynthFilterCutoff;
    unsigned char i = 0, length = 32;
    volatile unsigned char source;
    /* The bin byte is free to hold the pair sum during reduction. */
    unsigned char bin;
    unsigned int weight, sample;
    unsigned char next;

    MemSet(wSynthBufA, 0, sizeof(wSynthBufA));
    MemSet(wSynthBufB, 0, sizeof(wSynthBufB));
    while (step < 128) {
        source = 0;
        step <<= 1;
        length >>= 1;
        for (i = 0; i < length; ++i) {
            wSynthRenderPtr = &wSynthWaveScratch[i];
            bin = wSynthWaveScratch[source++];
            bin += wSynthWaveScratch[source++];
            bin >>= 1;
            *wSynthRenderPtr = bin;
        }
    }
    /* The reduced buffer length is a power of two. */
    --length;
    for (;;) {
        bin = phase >> 8;
        weight = (unsigned char)phase;
        sample = wSynthWaveScratch[SynthWrapIndex32(i)];
        if (bin == 32) {
            for (i = 0; i < 32; ++i) {
                register unsigned char average;
                wSynthRenderPtr = &wSynthWaveScratch[SynthWrapIndex32(i)];
                wSynthRenderVal = wSynthBufA[i];
                average = wSynthRenderVal / wSynthBufB[i];
                *wSynthRenderPtr = average;
            }
            return;
        }
        next = (bin + 1) & 31;
        wNextBin = &wSynthBufA[next];
        wBinSum = *wNextBin;
        wBinSum += sample * weight;
        *wNextBin = wBinSum;
        wSynthRenderVal = wSynthBufB[next];
        wSynthRenderVal += weight;
        wSynthBufB[next] = wSynthRenderVal;
        weight = 256 - weight;
        wBinSum = wSynthBufA[bin];
        wSynthBufA[bin] = wBinSum + sample * weight;
        wSynthBufB[bin] += weight;
        phase += step;
        ++i;
        i &= length;
    }
}

/* Keep a pair sum in B across the second byte fetch. C is free for the
   postincrement index. HL still points to the index when the adjacent
   spill is removed. The following iteration overwrites the sum.
replace {
ld a,(de)
dec hl
ld (hl+),a
ld b,(hl)
inc (hl)
ld a,#<%1
add a,b
ld e,a
ld a,#>%1
adc a,#0x00
ld d,a
ld a,(de)
dec hl
add a,(hl)
ld (hl),a
ld a,(hl)
srl a
ld (hl),a
ld hl,#%2 + 0
ld e,(hl)
inc hl
ld d,(hl)
lda hl,%3
ld a,(hl)
ld (de),a
} by {
ld a,(de)
ld b,a
ld c,(hl)
inc (hl)
ld a,#<%1
add a,c
ld e,a
ld a,#>%1
adc a,#0x00
ld d,a
ld a,(de)
add a,b
ld b,a
srl b
ld hl,#%2 + 0
ld e,(hl)
inc hl
ld d,(hl)
ld a,b
ld (de),a
}
*/

/* Split a word into two byte temporaries in C then B.
   The discarded upper byte of the shift needs no zero extension.
replace {
ld b,(hl)
ld c,#0x00
lda hl,%1
ld (hl),b
lda hl,%2
ld c,(hl)
lda hl,%3
ld (hl),c
inc hl
ld (hl),#0x00
} by {
ld c,(hl)
lda hl,%1
ld (hl),c
lda hl,%2
ld b,(hl)
lda hl,%3
ld (hl),b
inc hl
ld (hl),#0x00
}
*/

/* Use the same spill for both passes' doubled array index. Normalization
   runs only on exit, so the accumulation index at SP+4 is dead. With
   the index in memory, SDCC forms each address using a DE base and a
   zero-extended HL offset. The second addition clobbers HL, so reload
   the dividend pointer before pushing it.
replace {
add a,a
ld c,a
ld a,#<%1
add a,c
ld e,a
ld a,#>%1
adc a,#0x00
ld d,a
ld a,(de)
ld hl,#%2 + 0
ld (hl),a
inc de
ld a,(de)
inc hl
ld (hl),a
ld a,#<%3
add a,c
ld e,a
ld a,#>%3
adc a,#0x00
ld d,a
ld a,(de)
ld c,a
inc de
ld a,(de)
ld b,a
push bc
dec hl
ld a,(hl+)
} by {
add a,a
lda hl,4(sp)
ld (hl),a
ld de,#%1 + 0
ld l,a
ld h,#0x00
add hl,de
ld e,l
ld d,h
ld a,(de)
ld hl,#%2 + 0
ld (hl),a
inc de
ld a,(de)
inc hl
ld (hl),a
ld de,#%3 + 0
lda hl,4(sp)
ld l,(hl)
ld h,#0x00
add hl,de
ld e,l
ld d,h
ld a,(de)
ld c,a
inc de
ld a,(de)
ld b,a
push bc
ld hl,#%2 + 0
ld a,(hl+)
}
*/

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
   scratch word. The bined reload below is its only remaining use.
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
ld hl,#_wSynthRenderVal + 0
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
ld hl,#_wSynthRenderVal + 0
ld l,(hl)
}
*/
