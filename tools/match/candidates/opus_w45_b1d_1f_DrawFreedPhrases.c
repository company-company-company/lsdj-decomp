extern unsigned int wVramCursor;
extern unsigned char wPhraseDedupScratch;
extern unsigned char wPhraseDedupScratch2;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawStringTile20(void) nonbanked;
extern unsigned char IsPhraseUsedFar(unsigned char phrase) nonbanked;
extern unsigned char FindDupPhrase(unsigned char phrase, unsigned char other) nonbanked;
extern void RemapPhraseRefs(unsigned char from, unsigned char to) nonbanked;

void DrawFreedPhrases(void) nonbanked {
    unsigned char phrase;
    unsigned char other;
    for (phrase = 0; phrase < 0xff; phrase++) {
        if (IsPhraseUsedFar(phrase)) {
            wVramCursor = 0x98ae;
            DrawHexByte(phrase);
            for (other = phrase + 1; other < 0xff; other++) {
                wPhraseDedupScratch = IsPhraseUsedFar(other);
                if (!wPhraseDedupScratch) continue;
                wPhraseDedupScratch2 = FindDupPhrase(phrase, other);
                if (wPhraseDedupScratch2) {
                    RemapPhraseRefs(other, phrase);
                }
            }
        }
    }
    wVramCursor = 0x98ae;
    DrawStringTile20();
    DrawStringTile20();
}

/* CP and the fallthrough branch preserve the stack byte in A.
   Handle this before rebasing stack operands into assembler expressions.
replace {
lda hl,%1
ld a,(hl)
cp %2
jp nc,%3
ld a,(hl)
} by {
lda hl,%1
ld a,(hl)
cp %2
jp nc,%3
}
*/

/* Promote a single-use comparison result to C. C is dead on both
   successor edges. Cancel the two opposing HL adjustments.
replace {
rla
dec hl
ld (hl),a
xor a,a
or a,(hl)
jp z,%1
inc hl
ld a,(hl)
} by {
rla
ld c,a
or a,c
jp z,%1
ld a,(hl)
}
*/

/* Coalesce a one-use return spill into its private WRAM destination.
   Cleanup preserves E. Forward E into the test of the stored byte.
replace {
call %1
lda hl,%2
ld (hl),e
lda sp,%3
ld a,(hl)
ld hl,#%4 + 0
ld (hl),a
xor a,a
or a,(hl)
} by {
call %1
ld hl,#%4 + 0
ld (hl),e
lda sp,%3
ld a,e
or a,e
}
*/

/* The register copy of E dies at the store to private WRAM.
   Store the return byte directly and test it across argument cleanup.
replace {
call %1
ld %2,e
lda sp,%3
ld hl,#%4 + 0
ld (hl),%2
xor a,a
or a,(hl)
} by {
call %1
ld hl,#%4 + 0
ld (hl),e
lda sp,%3
ld a,e
or a,e
}
*/

/* All remaining stack references in this frame address
   locals above the two retired spills. Rebase them by the amount removed.
   These rules belong together and require a single function per unit.
replace {
lda hl,%1
} by {
lda hl,-2+%1
}
*/

/* Shrink the allocation after saving BC.
replace {
push bc
lda sp,%1
} by {
push bc
lda sp,2+%1
}
*/

/* Release the reduced frame before restoring BC.
replace {
lda sp,%1
pop bc
ret
} by {
lda sp,-2+%1
pop bc
ret
}
*/
