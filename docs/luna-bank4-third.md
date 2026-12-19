# Bank-4 third target: PhraseFindNoteFromCursor

Private native diagnostic only; no global manifest, core tool, or shared
peephole was changed.

## Bounds and semantic audit

`PhraseFindNoteFromCursor` begins at bank-4 CPU `$4087`, file offset `$10087`,
and ends at `$40b1` inclusive, immediately before `PhraseResolveCursorNote`
at `$40b2`. The exact ROM range is 43 bytes.

The routine loads `wPhraseRow` (`$c416`) into the working row and loops until
the row is `$ff`. For each row it calls `PhraseReadCmdVal` at `$4918` with
`(wPhrase, row)`. The unsigned compare at `$40a0-$40a4` continues upward only
when the returned command value is greater than `$40`; otherwise it returns the
current row. The continue path decrements the row and jumps to the loop head.
If the initial/terminal row is `$ff`, it returns `$ff`. The loop is therefore
bounded by the one-byte sentinel and has no data/code overlap.

The source models the legacy shift issue indirectly through the known helper
call and exact unsigned conditions; no shift loop is present in this target.

## Candidate and diagnostic

Candidate: `tools/match/candidates/luna_bank4_third.c`.

Private manifest: `tools/match/luna-bank4-third-investigations.json`.

Diagnostic command:

```text
python3 tools/match/diagnose.py PhraseFindNoteFromCursor --manifest tools/match/luna-bank4-third-investigations.json
```

Diagnostic attempt artifact: `build/diagnostics/PhraseFindNoteFromCursor-i0qvy5um`.
The native compiler emitted a complete function body, but the diagnostic
driver stopped before byte extraction with `function 'PhraseFindNoteFromCursor'
not found`; its listing parser did not recognize this function's generated
range. The emitted assembly is present in that artifact (`unit.asm`, with
`___PhraseFindNoteFromCursor_start/end`). Therefore no exact byte result is
claimed here. The source shape and semantic loop audit remain the deliverable;
no compiler or diagnostic-tool changes were made.

The first diagnostic exposed an important semantic correction: on the limit
condition the ROM returns the command value already in `E`, not the row. The
candidate was corrected accordingly. The best current shape is the ordinary
`while` loop with `return value`; artifact
`build/diagnostics/PhraseFindNoteFromCursor-80efrisz` is 45 bytes versus the
ROM's 43. Its only differences are the redundant `ld a,c` before pushing the
row after the zero jump, and `ld e,b` after the unsigned limit compare. The
explicit precheck/`for(;;)` variant was worse at 53 bytes
(`PhraseFindNoteFromCursor-xffskybw`) because it duplicated the sentinel exits.

The remaining body is semantically aligned with the ROM: `$ff`
sentinel, row-then-phrase call order, unsigned `$40` limit, decrement/retry,
command-value return, `$ff` exhaustion, and BC restoration. Existing
With the existing `return_byte.peep`, the remaining issue is the `ld e,b`
value-forwarding instruction; that is a separate rule requiring proof if the
coordinator elects to add one.

The earlier runs had not enabled the separate `fold_conditional_a_reloads`
key. After adding exactly `"fold_conditional_a_reloads": true` to the private
manifest, diagnostic `build/diagnostics/PhraseFindNoteFromCursor-pwc0r84i`
removed the first redundant `ld a,c` and produced 44 bytes versus the ROM's 43.
Only `ld e,b` remains as an instruction difference.

Moving `value` to function scope and assigning it inside the loop was tested in
`build/diagnostics/PhraseFindNoteFromCursor-4uh69r1t`; it is identical at 45
bytes and still emits `ld e,b`. The helper result is first copied into `B` for
the compare, so ordinary C `return value` follows the compiler's stored-value
path rather than naturally preserving the helper's `E`. The ROM instead jumps
to the common epilogue with `E` untouched. No unsafe peephole was used. The
existing conditional-fold configuration also did not remove the observed
post-`cp $ff` `ld a,c` in this shape.
