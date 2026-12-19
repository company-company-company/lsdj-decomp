# Bank-4 next target: PhraseModeTile

This is a diagnostic candidate, not an acceptance claim. No global manifest was
changed and no Windows compiler was used.

## Bounds and control flow

`PhraseModeTile` begins at bank-4 CPU address `$405d`, file offset `$1005d`,
and ends at `$4070` inclusive, immediately before `PhraseReadCmdValCursor` at
`$4071`. The exact ROM range is therefore `$1405d-$14070`, 20 bytes.

The complete flow is bounded and ordinary stack ABI:

- entry saves BC at `$405d`;
- reads `wSongCol` at `$c41d`;
- compares it with `3`;
- selects `$78` when equal and `$6c` otherwise;
- copies the result from `C` to `E`, restores BC, and returns at `$4070`.

The routine has no calls, no loops, no writes, and no ambiguous data range.
Its only external symbol is `wSongCol` at `$c41d`.

## Candidate

`tools/match/candidates/luna_bank4_next.c` expresses the same branch with an
`unsigned char` return and no helper boundary.

## Private native diagnostic

Manifest: `tools/match/luna-bank4-next-investigations.json`.

Diagnostic command used:

```text
python3 tools/match/diagnose.py PhraseModeTile --manifest tools/match/luna-bank4-next-investigations.json
```

The direct-return shape produced artifact `build/diagnostics/PhraseModeTile-e93f2n56`:
`false`, ROM 20 bytes versus candidate 22 bytes. Native SDCC omitted the ROM's
`push bc`/`pop bc` and emitted direct `E` returns.

The single-assignment local shape requested for follow-up, with the existing
`fold_conditional_trampolines` transform enabled, produced artifact
`build/diagnostics/PhraseModeTile-rko458rn`:

```text
exact bytes: True; expected 20, compiled 20
instruction edits: 0 groups
```

This is diagnostic evidence only; no acceptance manifest or shared peephole was
changed.
