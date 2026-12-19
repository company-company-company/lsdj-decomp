# Bank 5 second bounded native diagnostic

## Selected function

`MapCancelSelection` is a complete ordinary nonbanked, no-argument function at
bank-local `$421a–$4232` (25 bytes), absent from `tools/match/functions.json`.
It checks `wCursorMode` (`$c413`) for mode 4 and, only then, calls the banked
restore routine at bank 5 address `$747d` through the word-address `FarCall`.

The draft is [luna_bank5_second.c](../tools/match/candidates/luna_bank5_second.c).
The scoped native configuration is
[luna-bank5-second-investigations.json](../tools/match/luna-bank5-second-investigations.json).
It uses native `--nogcse` and the existing conditional-trampoline fold only;
no new peephole or global manifest entry was added. The C uses the verified
native data model: byte globals/arguments, 16-bit `unsigned int` address
arguments, and no accidental widening beyond the FarCall word address.

## Diagnostic

The direct literal trial compiled to 23 bytes versus the 25-byte target; the
report is [MapCancelSelection-mhw5rz2n/report.txt](../build/diagnostics/MapCancelSelection-mhw5rz2n/report.txt).

The best source-shape trial names `RestoreSelectionState` and casts its
function address to the existing word-address `FarCall` ABI. It compiled to
26 bytes versus the 25-byte target, with one instruction group remaining:
native SDCC emits `ld c,$7d; ld b,$74` where the ROM has `ld bc,$747d`.
The exact report is
[MapCancelSelection-9deypmu2/report.txt](../build/diagnostics/MapCancelSelection-9deypmu2/report.txt).

With the existing `tools/match/word_literals.peep` selected, the canonical
word-load rewrite reduces the native output to the exact 25-byte target:
[report.txt](../build/diagnostics/MapCancelSelection-uangy2g9/report.txt).
The result is exact bytes `True`; the peephole and compiler flags were not
changed.

A local `unsigned int target` trial regressed to two groups and was reverted;
its evidence is [MapCancelSelection-z35d7mwv/report.txt](../build/diagnostics/MapCancelSelection-z35d7mwv/report.txt).
This is diagnostic evidence only, not an acceptance claim.
