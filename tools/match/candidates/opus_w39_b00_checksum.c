extern unsigned int ChecksumRomBank(void) nonbanked;

unsigned char CheckRomChecksum(void) nonbanked {
    unsigned char bank;
    unsigned char low = *(unsigned char *)0x014f;
    volatile unsigned char high = *(unsigned char *)0x014e;
    unsigned int sum = 0;
    unsigned int address;

    for (address = 0; address < 0x4000u; address++)
        sum += *(unsigned char *)address;
    {
        volatile unsigned char *select;
        for (bank = 1, select = (unsigned char *)0x2000; bank < 64; bank++) {
            *select = bank;
            sum = ChecksumRomBank() + sum;
        }
    }
    sum -= high;
    sum -= low;
    {
        unsigned char lowMatches = (unsigned char)sum == low;
        return lowMatches && (sum >> 8) == (unsigned int)high;
    }
}

/* Unsigned word bound in a pointer walk. Adding -bound carries exactly
   when the pointer is at or above a nonzero bound. The fallthrough loads
   the pointer again, and the exit has no live DE, HL or flag values.
replace {
xor a,a
lda hl,%1
ld a,(hl)
sbc a,#%2 ; 2
inc hl
ld a,(hl)
sbc a,#%3 ; 2
jp nc,%4
dec hl
ld e,(hl)
inc hl
ld d,(hl)
} by {
lda hl,%1
ld e,(hl)
inc hl
ld d,(hl)
ld hl,#-(%3*256+%2)
add hl,de
jp c,%4
lda hl,%1
ld e,(hl)
inc hl
ld d,(hl)
}
*/

/* Keep a word return in BC for a following stack addition. SDCC
   initially allocates its bytes in reverse order, then copies them
   back to DE for ADD. BC is dead after the addition.
replace {
ld c,d
ld b,e
ld e,b
ld d,c
lda hl,%1
ld a,(hl+)
ld h,(hl)
ld l,a
add hl,de
} by {
ld b,d
ld c,e
lda hl,%1
ld a,(hl+)
ld h,(hl)
ld l,a
add hl,bc
}
*/

/* Share the zero extension between successive byte subtractions.
   No instruction between the two extensions touches B.
replace {
ld b,#0x00
dec hl
dec hl
ld e,(hl)
inc hl
ld d,(hl)
ld a,e
sub a,c
ld e,a
ld a,d
sbc a,b
ld (hl),a
dec hl
ld (hl),e
lda hl,%1
ld c,(hl)
ld b,#0x00
} by {
ld b,#0x00
dec hl
dec hl
ld e,(hl)
inc hl
ld d,(hl)
ld a,e
sub a,c
ld e,a
ld a,d
sbc a,b
ld (hl),a
dec hl
ld (hl),e
lda hl,%1
ld c,(hl)
}
*/

/* Forward a just-stored byte into the byte scratch register when
   fetching the next operand will overwrite A. C is dead here. SDCC
   itself emits CP A for the low-byte equality, as in the ROM. Leave
   that comparison untouched.
replace {
ld (hl),e
ld a,(hl)
lda hl,%1
ld a,(hl)
cp a ; 5
} by {
ld (hl),e
ld c,e
lda hl,%1
ld a,(hl)
cp a ; 5
}
*/

/* Stack slot coalescing for the disjoint scopes above. SDCC places
   a word spill at SP, then a byte local, then a pointer. The pointer
   dies before the byte is assigned, so they can share the pointer's
   low byte. Shrink the frame by one and rebase its older locals.
   The spill and byte keep their offsets. This unit has no stacked
   call arguments or HL walks across the shared slot boundary.
replace {
push bc
lda sp,-%1
} by {
push bc
lda sp,1-%1
}
replace {
lda sp,%1
pop bc
ret
} by {
lda sp,-1+%1
pop bc
ret
}
replace {
lda hl,%1
} by {
lda hl,-1+%1
}
replace {
lda hl,-1+0(sp)
} by {
lda hl,0(sp)
}
replace {
lda hl,-1+2(sp)
} by {
lda hl,2(sp)
}
*/
