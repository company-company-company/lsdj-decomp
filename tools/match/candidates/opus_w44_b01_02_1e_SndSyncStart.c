extern sfr unsigned char hSoundCh;
extern unsigned char wSavedScreen, wChainRow, wSyncMode, wSongRow;
extern unsigned char wChanChain[], wChanActive[], wChanPhrase[], wChanSongRow[], wChanChainRow[];
extern unsigned char ReadSeqByte(unsigned char channel, unsigned char row) nonbanked;
extern unsigned char SndGetChainPhrase(unsigned char chain, unsigned char row) nonbanked;
extern unsigned char ModU8(unsigned char value, unsigned char divisor) nonbanked;

void SndSyncStart(void) nonbanked {
    unsigned char fromCursor = wChainRow && (wSavedScreen && wSavedScreen != 4)
        && (wSyncMode == 0 || wSyncMode == 5);
    unsigned char *chain, *active, *phrase;
    unsigned char row, length, start;

    for (hSoundCh = 0; hSoundCh < 4; ++hSoundCh) {
        chain = &wChanChain[hSoundCh];
        active = &wChanActive[hSoundCh];
        phrase = &wChanPhrase[hSoundCh];
        *active = 1;
        wChanSongRow[hSoundCh] = wSongRow;
        *chain = ReadSeqByte(hSoundCh, wSongRow);
        if (*chain & 0x80) {
            /* Back up to the most recent populated song row for this channel. */
            row = wSongRow;
            while ((ReadSeqByte(hSoundCh, row) & 0x80) && row)
                --row;
            wChanSongRow[hSoundCh] = row;
            *chain = ReadSeqByte(hSoundCh, row);
            if (*chain & 0x80) {
                *active = 0;
                continue;
            }
        }
        wChanChainRow[hSoundCh] = 0xff;
        *phrase = SndGetChainPhrase(*chain, 0);
        if (*phrase == 0xff) {
            *active = 0;
            continue;
        }
        if (fromCursor) {
            length = 1;
            while (length <= wChainRow && SndGetChainPhrase(*chain, length) != 0xff)
                ++length;
            /* Wrap the editor cursor at the first empty phrase. */
            start = wChainRow;
            start = ModU8(start, length);
            wChanChainRow[hSoundCh] = start - 1;
            *phrase = SndGetChainPhrase(*chain, start);
        }
    }
}

/* SDCC peephole for forwarding a byte from a nonvolatile source
   through a WRAM store. Even an alias would write back the same
   byte. Neither LD changes flags, HL, DE or the value in A.
replace {
ld a,(hl)
ld (de),a
ld a,(hl)
push af
} by {
ld a,(hl)
ld (de),a
push af
}
*/

/* Use the nearer of two private scratch bytes below a loop counter
   for a short-lived comparison. The branch consumes its last use.
   The next rule uses the farther byte for a call argument instead.
replace {
sbc a,(hl) ; 2
ld a,#0x00
rla
dec hl
dec hl
ld (hl),a
xor a,a
or a,(hl)
jp nz,%1
} by {
sbc a,(hl) ; 2
ld a,#0x00
rla
dec hl
ld (hl),a
xor a,a
or a,(hl)
jp nz,%1
}
*/

/* Move the saved argument one slot lower. The extra INC and DEC
   keep the other argument at its original address across PUSH AF.
   Both slots are dead after the call and neither address escapes.
replace {
ld a,(de)
lda hl,%1
ld (hl+),a
ld a,(hl)
push af
inc sp
dec hl
ld a,(hl)
push af
inc sp
call %2
} by {
ld a,(de)
lda hl,-1+%1
ld (hl+),a
inc hl
ld a,(hl)
push af
inc sp
dec hl
dec hl
ld a,(hl)
push af
inc sp
call %2
}
*/

/* Here C still holds the channel index after saving a pointer and
   setting the active flag. Both stores are disjoint from HRAM.
   The immediate load kills A, and neither omitted load sets flags.
replace {
ldh a,%3 ; x
ld c,a
ld de,%5 + 0
ld l,c
ld h,#0x00
add hl,de
ld a,l
ld d,h
lda hl,%1
ld (hl+),a
ld (hl),d
inc hl
ld e,(hl)
inc hl
ld d,(hl)
ld a,#%2
ld (de),a
ldh a,%3 ; x
ld c,a
ld a,#%4
add a,c
} by {
ldh a,%3 ; x
ld c,a
ld de,%5 + 0
ld l,c
ld h,#0x00
add hl,de
ld a,l
ld d,h
lda hl,%1
ld (hl+),a
ld (hl),d
inc hl
ld e,(hl)
inc hl
ld d,(hl)
ld a,#%2
ld (de),a
ld a,#%4
add a,c
}
*/

/* Reuse a nonvolatile HRAM index in C when computing consecutive
   array pointers. Spilling the first pointer only writes local RAM.
   The next address calculation overwrites A before reading it.
replace {
ldh a,%1 ; x
ld c,a
ld de,%2 + 0
ld l,c
ld h,#0x00
add hl,de
ld a,l
ld d,h
lda hl,%3
ld (hl+),a
ld (hl),d
ldh a,%1 ; x
ld c,a
ld de,%4 + 0
ld l,c
ld h,#0x00
add hl,de
ld a,l
} by {
ldh a,%1 ; x
ld c,a
ld de,%2 + 0
ld l,c
ld h,#0x00
add hl,de
ld a,l
ld d,h
lda hl,%3
ld (hl+),a
ld (hl),d
ld de,%4 + 0
ld l,c
ld h,#0x00
add hl,de
ld a,l
}
*/
