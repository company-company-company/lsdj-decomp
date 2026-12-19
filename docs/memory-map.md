# Memory map

## Proven

- ROM is 64 banks of `$4000` bytes using MBC5 with only the low bank register
  needed for this image.
- ROM0 is `$0000..$3fff`; the switchable ROMX window is `$4000..$7fff`.
- The current bank is written at `$2000`. No bank-zero instruction writes the
  MBC5 high bank register at `$3000`.
- `$ff8c` and `$ff8d` are used around measured bank-transfer sequences; their
  exact semantic names remain unresolved.

Add names only after reads, writes, and callers support them.
