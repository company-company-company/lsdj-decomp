# Bank-4 second target: PhraseReadCmdValCursor

This is a private native diagnostic candidate, not an acceptance claim. The
global manifest and core tools were not changed.

## Bounds and semantic audit

`PhraseReadCmdValCursor` begins at bank-4 CPU `$4071`, file offset `$10071`,
and ends at `$4086` inclusive, immediately before `PhraseFindNoteFromCursor`
at `$4087`. The exact range is 22 bytes.

Control flow is complete and bounded: it saves BC, loads `wPhraseRow` from
`$c416`, pushes that row, loads the current phrase `wPhrase` from `$c414`,
pushes the phrase, calls `PhraseReadCmdVal` at bank-4 `$4918`, copies the byte
return from `E` to `C`, removes the two one-byte arguments, restores BC, and
returns. There are no loops, local labels, data-overlap concerns, or hidden
branches in the target range.

The semantic argument order is `(phrase, row)`: the source pushes row first
and phrase second under the stack ABI (`src/bank04.asm:83-86` and the preceding
instructions at `$4072-$407e`). The candidate preserves that order and calls
only the existing bounded helper `PhraseReadCmdVal`.

## Candidate and diagnostic

Candidate: `tools/match/candidates/luna_bank4_second.c`.

Private manifest: `tools/match/luna-bank4-second-investigations.json`.

Diagnostic command:

```text
python3 tools/match/diagnose.py PhraseReadCmdValCursor --manifest tools/match/luna-bank4-second-investigations.json
```

The initial direct-expression diagnostic was
`build/diagnostics/PhraseReadCmdValCursor-yuuwohbv`: same 22-byte size, but
with the row temporary and return forwarding shaped differently.

Using the existing `tools/match/return_byte.peep`, three local-shape variants
were tested:

- initialized local, artifact `PhraseReadCmdValCursor-p0bwqb1k` — exact 22 bytes;
- split declaration/assignment, artifact `PhraseReadCmdValCursor-6i40geg1` —
  exact 22 bytes;
- `register unsigned char row`, artifact
  `PhraseReadCmdValCursor-7122s6tp` — exact 22 bytes.

The retained candidate uses the simplest initialized local form. No peephole
was added or changed.
