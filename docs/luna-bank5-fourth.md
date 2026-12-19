# Bank 5 fourth bounded native diagnostic

## Selected function

`MapStartTransition` is a complete ordinary nonbanked function at bank-local
`$420c–$4219` (14 bytes), absent from `tools/match/functions.json`. It takes
one byte direction argument, stores it at `wMapMoveDir` (`$c903`), then writes
zero to `rSCX` (`$ff43`) and `rSCY` (`$ff42`). There are no branches or loops;
the boundary ends immediately before `MapCancelSelection` at `$421a`.

The draft is [luna_bank5_fourth.c](../tools/match/candidates/luna_bank5_fourth.c).
The scoped native configuration is
[luna-bank5-fourth-investigations.json](../tools/match/luna-bank5-fourth-investigations.json).
It uses native `--nogcse` only; no new peephole or global manifest entry was
added.

## Diagnostic

The direct source trial compiled to 16 bytes versus the 14-byte target, with
one instruction group: native SDCC reloads `A` with zero before the second
hardware write. The report is
[MapStartTransition-04ur5e4d/report.txt](../build/diagnostics/MapStartTransition-04ur5e4d/report.txt).

A chained-assignment trial was 16 bytes with two groups and was reverted; its
report is [MapStartTransition-lk9xb_pe/report.txt](../build/diagnostics/MapStartTransition-lk9xb_pe/report.txt).
The direct trial is the preserved best shape. This is diagnostic evidence, not
an acceptance claim.

The existing `tools/match/hardware_literals.peep` was then selected without
editing it or changing flags. The result remained 16 bytes versus 14, with
the same extra second `ld a,$00`; the scoped report is
[MapStartTransition-0n8ma5q5/report.txt](../build/diagnostics/MapStartTransition-0n8ma5q5/report.txt).

After the existing rule’s operand-capture fix, rerunning the same manifest
produced exact 14-byte output with zero instruction-edit groups:
[MapStartTransition-rf7w4ksc/report.txt](../build/diagnostics/MapStartTransition-rf7w4ksc/report.txt).
