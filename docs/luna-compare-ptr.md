# ComparePtrBytes recovery

Target: bank 0, `$0d8b-$0dbb` (49 bytes).

The inherited name is misleading: the routine receives two ordinary stack-ABI
byte pointers and writes through them. It reads both bytes and, only when the
second byte is less than the first, swaps the pointed-to values. Equality and
the first-byte-smaller case leave memory unchanged. Main review corrected
the initial inverted comparison: stack slot 2 is the right byte and slot 3
the left byte; the ROM subtracts right minus left before JP NC.

Candidate: `tools/match/candidates/luna_compare_ptr_bytes.c`.
Investigation manifest: `tools/match/luna-compare-ptr-investigations.json`.

The candidate uses `unsigned char *` parameters to preserve the byte loads and
stores. It has no external symbols, bank switching, or allocation. Native
diagnostics should use `--nogcse` and existing peepholes only; no new peephole
or shared compiler/core change is part of this recovery.

The initial candidate compiled to 51 bytes versus the 49-byte ROM range;
the mismatch was not merely register allocation. Main corrected the reversed
comparison and obtained 49 exact bytes with no peephole in diagnostic
`build/diagnostics/ComparePtrBytes-f4xh226a`.
