# Bank 6 `DrawSampleNameCell`

## Boundary audit

`DrawSampleNameCell` starts at CPU `$4026` and ends at `$405c`; `AccessWord`
starts at `$405d`. The target is therefore 55 bytes (`$4026..$405c`), with
one entry, one return, and no internal entry point or fall-through past the
return. It uses the ordinary stack ABI; the byte argument is read at `sp+4`
after `push bc`.

The draft is `tools/match/candidates/luna_sample_name_cell.c`. It models the
target's cell decrement, quotient/remainder split by 15, `+1` quotient,
`ChainScaleValue` conversion, sample-name read, and string draw.

## Native diagnostic

Manifest: `tools/match/luna-sample-name-investigations.json`.

Native diagnostic artifact: `build/diagnostics/DrawSampleNameCell-0auxxr8w`.

Result: exact bytes `False`; expected 55 bytes, compiled 57 bytes; two
instruction edit groups. The remaining differences are the target's `ld de,
$c935`/`ld [de],a` store versus the draft's HL-based volatile store, plus the
associated reload, and the rest of the call sequence aligns. This is
diagnostic evidence only, not an acceptance claim.

## `$C935` store trials

Three bounded native variants were tested. Array declaration plus
`wWordClipCell0[0] = cell` produced 55 bytes and one edit group:
`build/diagnostics/DrawSampleNameCell-tqpp4mto`. A local pointer initialized
from the global produced the same result (`5ba5678t`), and a local pointer
initialized to `$c935` also produced the same result (`8zt69ltn`).

The array form is retained as best. Its sole difference is target `ld c,a`
versus compiled `ld c,[hl]` after the store; the target `ld de,$c935` and
`ld [de],a` sequence now matches. No shared peephole was changed.

## Existing screen peephole diagnostic

The private manifest was then switched to the existing
`tools/match/screen.peep` without modifying it. Native diagnostic artifact:
`build/diagnostics/DrawSampleNameCell-gfbj6cq7`.

Result: exact bytes `True`; expected 55 bytes, compiled 55 bytes; zero
instruction edit groups. This exercises the existing local stack-byte
forwarding and stack-literal rules for this function. Main review is still
required before any acceptance or integration claim.
