# lsdj-decomp — working notes

Plain notes for whoever picks this up. Facts and traps, not a tutorial.

## 2026-12-18 — One compiler model

The [manifest](../tools/match/functions.json) has 687 functions and 142,092
matching bytes. Every entry goes through [model.py](../tools/match/model.py);
the 32 per-function passes, per-entry rule files and compiler flags are gone.
Read [compiler-model.md](compiler-model.md) first.

- 587 entries use this project's C, 3 are upstream C edited for 9.4.2
  (`candidates/v942_*.c`), 97 use upstream's under
  `vendor/lsdj-decompiled/c/` (symbols derived again for 9.4.2 with
  [derive_symbols.py](../tools/match/derive_symbols.py)).
- The same routine can have two names: ours in `tools/match/candidates/` and
  upstream's in `vendor/`. Unifying names is open.
- The audit ([code_kind.py](../tools/match/code_kind.py)) finds no compiled C
  outside the manifest. What remains is hand-written assembly and data.
- Open: the six `lsdj-alloc` functions, and `tools/match/candidates/` still holds about 2,200 unused
  exploration files.
- DefaultInstrument remains classified as data.

## Earlier history

The dated working log from September to December 2026 was removed from this
file on 2026-12-18. It remains in the Git history of `docs/HANDOFF.md`.
