# Bank 5 fifth bounded native diagnostic

## Selected function

`DrawCmdLetter` is a complete ordinary nonbanked function at bank-local
`$42a4–$42d4` (49 bytes), absent from `tools/match/functions.json`. It takes
one byte command argument and calls `DrawStringIndexed` with
`FxMnemonics[command]` when `command <= $13`; for all larger values it passes
tile `$3f`. The oracle's carry/rotate/OR sequence was audited as this exact
boolean bound, including the out-of-range default.

The draft is [luna_bank5_fifth.c](../tools/match/candidates/luna_bank5_fifth.c).
The scoped native configuration is
[luna-bank5-fifth-investigations.json](../tools/match/luna-bank5-fifth-investigations.json).
It uses native `--nogcse` and the existing conditional-trampoline fold only;
no new peephole or global manifest entry was added.

## Diagnostic

The direct branch trial compiled to 44 bytes versus the 49-byte target, with
three instruction-edit groups; native SDCC uses a direct carry branch where
the ROM materializes the boolean through `rla`/`or`/`sub`. Its report is
[DrawCmdLetter-rxyxgefj/report.txt](../build/diagnostics/DrawCmdLetter-rxyxgefj/report.txt).

A common-draw result-variable trial regressed to 34 bytes with four groups and
was reverted; its report is
[DrawCmdLetter-zaguzh3v/report.txt](../build/diagnostics/DrawCmdLetter-zaguzh3v/report.txt).
The 44-byte direct branch is the preserved best trial. These are diagnostic
results only, not an acceptance claim.

The requested ternary/common-call shape was then selected:
`DrawStringIndexed(!(command > 0x13) ? FxMnemonics[command] : 0x3f)`.
Without a peephole it compiled to 51 bytes with two extra `xor a,a`
instructions. With the existing `tools/match/screen.peep` selected, it
diagnoses exact at 49 bytes with zero instruction-edit groups:
[DrawCmdLetter-10ove6k2/report.txt](../build/diagnostics/DrawCmdLetter-10ove6k2/report.txt).
The ternary source shape and existing peephole selection are preserved.
