# Bank $04 audit (LSDj 9.4.2)

Read-only, bounded classification audit. Counts below cover only ranges that
are still emitted as instructions in `src/bank04.asm`; they are not a bank or
whole-ROM completion denominator.

## Confident data still emitted as code

Physical offsets use bank $04's ROM base `$10000` and the bank-window offset
(`physical = $10000 + CPU - $4000`). Ranges are half-open.

| CPU range | Physical range | Bytes | Classification | Instruction/source evidence |
| --- | --- | ---: | --- | --- |
| `$429E–$42A8` | `$1029E–$102A8` | 10 | Two 5-byte phrase-cursor glyph tables | `src/bank04.asm:4257–429D` selects `$429E` or `$42A3` into `DE`, indexes the bytes by phrase column, and passes the selected tile to `GetTilemapAddr`; `src/bank04.asm:429E–42A7` currently decodes the glyph bytes as SM83 instructions before `PhraseInstrEntered` begins at `$42A8`. |
| `$50FF–$510A` | `$110FF–$1110A` | 11 | Three NUL-terminated display strings: three spaces, `--`, and three spaces | `src/bank04.asm:5014–5018` loads `$5103` and calls `DrawString`; `src/bank04.asm:50FF–5109` is printable/NUL-delimited text currently decoded as `jr`/`dec`/`nop` instructions, immediately before `PhraseCurNoteIsKit` at `$510A`. |
| `$5500–$5533` | `$11500–$11533` | 51 | Remaining tail of `PhraseStepOnes`, a step/enable table containing predominantly `$01` values with `$00` entries | `symbols/bank04.sym:62–65` identifies `PhraseStepOnes` at `$54E3` as a table read by the four phrase edit handlers; `src/bank04.asm:3435` emits `$54E3–$54FF` as `$01` data, while `src/bank04.asm:5500–5532` decodes the continuation as repeated `ld bc,$0101`/`nop` instructions with embedded zero bytes. The data ends immediately before `CloneInstrAtCursor` at `$5533` (`symbols/bank04.sym:15`; `src/bank04.asm:3456`). Four consumers load `$54E3` (`src/bank04.asm:5987`, `6719`, `7556`, `8376`) and index it. |
| `$7D49–$7D5E` | `$13D49–$13D5E` | 21 | Two overlapping NUL-terminated strings: `CANCEL SELECT` and `SELECT` | `symbols/bank04.sym:1–7` names `TxtCancelSelect04` and `TxtSelect04`; `src/bank04.asm:7D35–7D3C` passes `$7D57` to `ShowMessage`, and `src/bank04.asm:9908–9929` shows both strings currently decoded as load/register/jump instructions, ending at the NUL `$7D5D` before `$FF` fill at `$7D5E`. |

None of the four ranges above is a computed `jp hl` dispatch object: they are
glyph bytes, NUL-terminated strings, or a constant step table consumed as
data. An object being table-shaped alone is not sufficient for classification;
an actually executed JP-entry table would remain executable code.

Audited true-data ranges: **4**. Audited bytes: **93**. These counts apply
only to the ranges above and must not be extrapolated to bank $04 or the ROM.

## Scope note

`tools/carve_clean.py` already lists the bank-$04 manual ranges
`$4C10–$4C14`, `$4CE1–$4CE5`, `$50D8–$50FF`, `$54E3–$5500`, and
`$55D1–$55DE` (bank-window offsets). Those existing `db` portions were not
recounted here. No global edits, regeneration, compilation, tracing, or
comparison command was run.
