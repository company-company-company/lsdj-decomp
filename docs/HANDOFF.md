# lsdj-decomp — working notes

Plain notes for whoever picks this up. Facts and traps, not a tutorial.

## 2026-12-18 — Wave 53 targets matched

The [manifest](../tools/match/functions.json) covers all 17 requested ranges
with 660 accepted functions and 108,545 matching bytes. The ten instrument
cases share the frame and exit of [InstrScreenInput](../tools/match/candidates/instr_screen_input.c)
in bank 3 ($541f through $7a7a). $66f5 is its jump table.
DefaultInstrument remains classified as data.

The new lowering passes are [register_layout.py](../tools/match/register_layout.py)
and [private_reloads.py](../tools/match/private_reloads.py). PhraseHandleInput
uses an explicit ASxxxx `area:_DATA` placement for two private WRAM spills.
The previous allocator investigation is in `0369321`.

## Earlier history

The dated working log from September to December 2026 was removed from this
file on 2026-12-18. It remains in the Git history of `docs/HANDOFF.md`.
