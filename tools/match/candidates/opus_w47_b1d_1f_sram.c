/* Restore an unused wave frame or synth to its project defaults. */
extern volatile unsigned char rRAMB, rRAMG;
extern const unsigned char DefaultWaveFrameB1F[16], DefaultSynthParams[16];

extern void disable_interrupts(void) nonbanked;
extern void enable_interrupts(void) nonbanked;
extern void memcpy(void *dst, const void *src, unsigned int count) nonbanked;

void InstrHPhraseAddr(unsigned char frame) nonbanked {
    unsigned char *dst = (unsigned char *)0xa000 + ((unsigned int)frame << 4);

    rRAMB = 3;
    disable_interrupts();
    rRAMG = 0x0a;
    memcpy(dst, DefaultWaveFrameB1F, sizeof(DefaultWaveFrameB1F));
    rRAMG = 0;
    enable_interrupts();
}

void InstrHSongAddr(unsigned char synth) nonbanked {
    unsigned char *dst = (unsigned char *)0xbeb2 + ((unsigned int)synth << 4);

    rRAMB = 1;
    disable_interrupts();
    rRAMG = 0x0a;
    memcpy(dst, DefaultSynthParams, sizeof(DefaultSynthParams));
    rRAMG = 0;
    enable_interrupts();
}

/* Inline the two single-instruction GBDK interrupt primitives in SDCC's
   peephole pass. Both library routines end with a plain return.
replace {
call _disable_interrupts
} by {
di
}
replace {
call _enable_interrupts
} by {
ei
}
*/

/* The value just loaded from B gives the same OR result and flags.
replace {
ld a,b
or a,a
} by {
ld a,b
or a,b
}
*/
