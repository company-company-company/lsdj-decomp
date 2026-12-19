# Bank 5 bounded native diagnostic

## Selected function

`MapUpdateTopRow` is a complete ordinary nonbanked, no-argument function at
bank-local `$4000–$403f` (64 bytes). It is absent from `tools/match/functions.json`.
The oracle checks `wMapRow == 1`, then maps `wMapCol` to the project/synth
columns: `0 -> (0,2)`, `1..2 -> (1,2)`, and `>=3 -> (2,3)`.

The draft is [luna_bank5_next.c](../tools/match/candidates/luna_bank5_next.c).
The scoped native configuration is
[luna-bank5-next-investigations.json](../tools/match/luna-bank5-next-investigations.json).
It uses only native `--nogcse`; no new peephole or global manifest entry was
added.

## Diagnostic

The diagnostic command was run only for `MapUpdateTopRow` using the scoped
investigation file. Exact bytes and the complete report are retained at:

- [report.txt](../build/diagnostics/MapUpdateTopRow-7q8bp8eb/report.txt)

With the existing `fold_conditional_trampolines` transform enabled and the
branches ordered as `>2`, `1..2`, then zero, the best result is exact bytes
`False`; expected 64 bytes, compiled 65 bytes, with 1 instruction-edit group.
The only remaining instruction difference is an extra `or a,a` before the zero
branch at CPU `$4011`.

The corresponding pre-peephole diagnostic is
[report.txt](../build/diagnostics/MapUpdateTopRow-76bidya8/report.txt).

Using the existing exhaustive `tools/match/screen.peep` rule set (including
the generic `or a,(hl); or a,a -> or a,(hl)` rule) produces an exact 64-byte
diagnostic result:
[report.txt](../build/diagnostics/MapUpdateTopRow-j2eegxz1/report.txt).
This is diagnostic evidence only; registration in the global acceptance
manifest remains with the main integration owner.

A pointer-sharing source trial was also diagnosed at
[report.txt](../build/diagnostics/MapUpdateTopRow-9bqc0am3/report.txt);
it regressed to 68 bytes and is not preserved.

This note is a source/detection record, not an acceptance claim.
