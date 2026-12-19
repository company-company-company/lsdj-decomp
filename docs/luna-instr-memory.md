# Instrument-memory accessor candidate drafts

These are independent wrappers drafted from the bank-0 and bank-3 assembly.
No shared manifest, acceptance metadata, or core source was changed.

## `ReadInstrByte`

Assembly range `$0A91–$0AE1` (81 bytes). The stack frame reads the first
argument at `sp+6` and the second at `sp+7`, so the candidate ABI is
`ReadInstrByte(instrument, field)`. It preserves the guards `instrument < $40`
and `field < $10`, computes `$B080 + (instrument << 4) + field`, and returns
`ReadSongByte(1, address + field)` directly.

Exact external map: `DebugTrap=$1482`, `ReadSongByte=$14D1`.

## `WriteCurrentInstrByte`

Assembly range `$4000–$4014` (21 bytes). With no prologue, the first public
argument is at `sp+2` and the second at `sp+3`. The wrapper pushes the second
argument first, then the first argument, then `wInstrument`, and calls
`WriteInstrByte`; the candidate ABI is therefore
`WriteCurrentInstrByte(field, value)`, forwarding as
`WriteInstrByte(Instrument, field, value)`. The pushes are right-to-left;
their order is not the C argument order.

Exact external map: `Instrument=$C576`, `WriteInstrByte=$0953`.

## Native diagnostics

The private manifest is
`tools/match/luna-instr-memory-investigations.json`. Diagnostics use native
`--nogcse`; acceptance promotion remains with the main agent.

Results from the authorized native diagnostics:

- `WriteCurrentInstrByte`: exact, 21/21 bytes; artifacts:
  `build/diagnostics/WriteCurrentInstrByte-pl80cxtr`.
- `ReadInstrByte`: not exact, 89 compiled bytes versus 81 expected; latest
  artifacts: `build/diagnostics/ReadInstrByte-z073q97z`. An explicit
  `unsigned short` widening before the five-bit shift produced the same
  89-byte result; it did not recover the target `RL C/RL B` loop or direct
  `BC`/`DE` address lowering.

Bounded follow-up trial: the source now uses an explicit `unsigned int`
offset and `(unsigned int)instrument` before shifting, because this toolchain
documents `char == short` and has a separate `SHORTSIZE` configuration. The
trial is diagnostic-only and does not change the parked status or acceptance
metadata.

The explicit-`unsigned int` trial remained non-exact: 90 compiled bytes versus
81 expected. Latest artifacts:
`build/diagnostics/ReadInstrByte-47wykqab`.

The reviewed current trial uses explicit `unsigned int` widening before the
four-shift operation and a direct `ReadSongByte(1, address + field)` return.
With the existing `return_byte.peep` rule in the private manifest, it matches
exactly: 81/81 bytes. This is diagnostic evidence, not an acceptance claim;
no inline assembly, new transform, shared peephole, or acceptance-manifest
edit was used. Artifact: `build/diagnostics/ReadInstrByte-zsh5o9p9`.
