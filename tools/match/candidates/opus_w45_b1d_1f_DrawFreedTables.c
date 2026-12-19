extern unsigned int wVramCursor;
extern unsigned char wPhraseDedupScratch5;
extern void DrawHexByte(unsigned char value) nonbanked;
extern void DrawString(char *text) nonbanked;
extern unsigned char IsTableFree(unsigned int table) nonbanked;
extern unsigned char FindDupTable(unsigned char table, unsigned char other) nonbanked;
extern void RemapCmdTableRefs(unsigned char from, unsigned char to) nonbanked;

void DrawFreedTables(void) nonbanked {
    unsigned char table;
    unsigned char other;
    for (table = 0; table < 0x20; table++) {
        if (!IsTableFree(table)) {
            wVramCursor = 0x98ae;
            DrawHexByte(table);
            for (other = table + 1; other < 0x20; other++) {
                if (IsTableFree(other)) continue;
                wPhraseDedupScratch5 = FindDupTable(table, other);
                if (wPhraseDedupScratch5) {
                    RemapCmdTableRefs(other, table);
                }
            }
        }
    }
    wVramCursor = 0x98ae;
    DrawString("OK");
}

/* With C holding the return test, use the free B for the loop increment.
   Neither byte of BC is live across this back edge.
replace {
add a,#%1
ld c,a
ld (hl),c
jp %2
} by {
add a,#%1
ld b,a
ld (hl),b
jp %2
}
*/

/* A Boolean stored two stack slots below the compared byte is still in A.
   OR A sets the same flags as clearing A and ORing the copy.
replace {
rla
dec hl
dec hl
ld (hl),a
xor a,a
or a,(hl)
} by {
rla
dec hl
dec hl
ld (hl),a
or a,a
}
*/

/* Use free C for the single-use call result instead of a stack spill.
   C dies after the test. The argument cleanup leaves C unchanged.
replace {
call %1
lda hl,%2
ld (hl),e
lda sp,%3
xor a,a
or a,(hl)
} by {
call %1
ld c,e
lda sp,%3
xor a,a
or a,c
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
   locals above the retired spill. Rebase them by the amount removed.
   These rules belong together and require a single function per unit.
replace {
lda hl,%1
} by {
lda hl,-1+%1
}
*/

/* Shrink the allocation after saving BC.
replace {
push bc
lda sp,%1
} by {
push bc
lda sp,1+%1
}
*/

/* Release the reduced frame before restoring BC.
replace {
lda sp,%1
pop bc
ret
} by {
lda sp,-1+%1
pop bc
ret
}
*/

/* CP and the fallthrough branch preserve the stack byte in A.
   The rebase above uses assembler expressions for stack operands.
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
