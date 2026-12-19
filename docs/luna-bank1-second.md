# Bank-1 second bounded helper

Selected helper: `CheckJkMarker`, bank-1 `$4811–$4847` inclusive, 55 bytes
(`$37`). ABI evidence shows no caller arguments: the routine saves/restores
`BC`, calls `ReadSongByte` twice, and returns its boolean status in `E`.

It reads bank 4 addresses `$A13E` and `$A13F`, requiring bytes `$6A` and
`$6B` respectively. Any failed comparison returns zero; both successes return
one. The draft uses an ordinary no-argument `unsigned char` return and does
not rely on hand-passed registers.

Native trials use `--nogcse` and the existing conditional-trampoline fold.
No global manifest, core source, Windows compiler, or new peephole is used.
