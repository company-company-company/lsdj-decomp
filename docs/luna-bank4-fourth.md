# Bank-4 fourth target: PhraseResolveCursorNote

Private native diagnostic only. No global manifest, core tool, or shared
peephole was changed.

## Bounds and semantic audit

`PhraseResolveCursorNote` begins at bank-4 CPU `$40b2`, file offset `$100b2`,
and ends at `$4105` inclusive, immediately before `SetColInstrument` at
`$4106`. The exact range is 84 bytes, within the requested limit.

The routine is ordinary stack ABI: it saves/restores BC and takes one byte at
`sp+4`. It first stores that value at `$c907`, returns unless `wSongCol == 3`,
then returns if `wCursorMode == 4`. Otherwise it calls
`PhraseFindNoteFromCursor`; a result `>= $40` returns. For a result below `$40`,
it calls `ReadInstrByte` for field 0 of that instrument, and only when the
returned type equals 3 does it call `WriteInstrByte` for field 4 with the
original value.

The call argument order follows the existing bank-0 ABI evidence: the source
forms are `ReadInstrByte(note, 0)` and `WriteInstrByte(note, 4, value)`, while
the generated code pushes the later arguments first. The `$c907` store is
modeled as `PhraseCursorNotes[wSongCol]`, preserving the ROM's indexed address
calculation rather than forcing an absolute store.

## Candidate and diagnostic

Candidate: `tools/match/candidates/luna_bank4_fourth.c`.

Private manifest: `tools/match/luna-bank4-fourth-investigations.json`.

Diagnostic command:

```text
python3 tools/match/diagnose.py PhraseResolveCursorNote --manifest tools/match/luna-bank4-fourth-investigations.json
```

The first direct-absolute-store/early-return shape produced
`PhraseResolveCursorNote-t1y36d3h`: 86 bytes versus 84, with different store
address and branch polarity shapes. The retained array-indexed store plus
nested positive-condition shape produced
`PhraseResolveCursorNote-18i6abzx`:

```text
exact bytes: True; expected 84, compiled 84
instruction edits: 0 groups
```

This is diagnostic evidence only, using existing folds and
`return_byte.peep`; no acceptance claim is made.
