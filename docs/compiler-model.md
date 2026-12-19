# The compiler model

LSDj 9.4.2 was built with GBDK 2.95 (SDCC 2.2.1). Its compiler also tracked
what the registers held and removed work stock SDCC 2.2.1 leaves in: reloads of
a value already in `a`, dead stores, jump trampolines, and a different 16-bit
compare. No stock compiler reproduces the ROM. With stock SDCC and no model,
320 of this project's first 660 C functions matched.

The model here is the one
[`gmoben/lsdj-decompiled`](https://github.com/gmoben/lsdj-decompiled) built
for LSDj 9.4.0. Every function goes through the same steps:

1. `sdcpp` and `sdcc` from the patched GBDK 2.95 source
   ([`tools/toolchain/native-295.patch`](../tools/toolchain/native-295.patch)).
2. The rules in [`tools/match/lsdj.peep`](../tools/match/lsdj.peep) and the
   passes of [`tools/match/peep.py`](../tools/match/peep.py), in the fixed
   order written in [`tools/match/model.py`](../tools/match/model.py).
3. `as-gbz80`, then relocation against the entry's symbol addresses and a
   byte comparison with the ROM.

An inventory entry has five keys: `function`, `source`, `offset`, `size`,
`symbols`. The verifier rejects any other key, so no entry can select a flag,
a rule file or a pass.

## Compiler changes that affect generated code

- A function call's result assigned to a global is not copied through a
  temporary first. Three functions show it (DeduplicatePhrases,
  DeduplicateChains, DeduplicateTables).
- Functions are nonbanked unless declared otherwise (`LSDJ_NONBANKED=1`,
  always set by the model), as in later GBDK 2.95 releases.
- `LSDJ_ALLOC` allocator directives, described below.

The rest of the patch makes a 2000-era compiler build and run correctly on a
64-bit host: allocation, literals, missing declarations, and four errors in
the original source that only show on a modern machine:

- a growing bit vector that was not zero-filled;
- an inline-assembly string allocated one byte short;
- a read before the start of an empty line (these two made the compiler
  abort on about one run in twelve on a large unit);
- negative constants converted from `double` straight to an unsigned type.
  On x86 that wraps; on arm64 it gives 0, so `s < -16` compiled as `s < 0`
  and `return -16` returned 0. A unit test covers it.

## What is not explained yet

Six functions need a `lsdj-alloc(Function): ...` comment in their C source:
CountFileBlocks, DrawInstrumentScreen, FileUpgradeClearRange, ResyncSynthWave,
WordScreenInput and WriteSynthWaveColumn. The directive tells the register
allocator that a register is occupied, or that a value must or must not be
spilled, at a given point. The ROM allocates as if that were so and nothing in
the source accounts for it. These are the only per-function inputs to the
compiler, and a unit test fails if a seventh appears.

`vendor/lsdj-decompiled/c/bank00/GbdkLib.c` is GBDK library code. GBDK's own
build compiled it, so it gets stock rules and the 16-bit compare only.

Three functions are different code in 9.4.2 than in 9.4.0. Their sources are
upstream's unit with the one function edited, under
`tools/match/candidates/v942_*.c`:

- `SendByteStep` waits while a serial transfer is in progress instead of
  calling the debug trap.
- `LoadProjectSettings` does not disable interrupts a second time.
- `SoundSpeechStep` saves the speech flag and restores it after the sample is
  set up, instead of setting it to 1.

## Was everything that was C found?

[`tools/match/code_kind.py`](../tools/match/code_kind.py) classifies every
labelled routine in the rebuilt disassembly, using upstream's criteria and its
hand-checked list keyed again by 9.4.2 address. Result on 2026-12-18:

| kind | routines | bytes |
| --- | --- | --- |
| matched C (the inventory) | 687 functions | 142,092 |
| compiled C not yet matched | 0 | 0 |
| hand-written assembly | 266 | 16,295 |
| GBDK/SDCC library assembly | 30 | 814 |
| undecided short leaves ("C?") | 30 | 371 |
| under 6 instructions | 54 | 182 |

The 30 undecided were read by hand. 29 are data the disassembler decoded as
instructions (text strings and small tables). One, `SndStartChannel` in bank
2, is hand-written: it builds addresses with `add a, $fc` / `ld l, a` and has
no stack frame. The 54 short ones are interrupt vectors, `rst` fillers, text,
unrolled stores and two-instruction stubs. A scan of 51,019 bytes carved as
data found no run with a compiled function's shape (`pop bc; ret` with
stack-relative loads and calls).

So by this audit every routine that was compiled from C is in the inventory.
The limits of that statement: the classification is a heuristic plus a
hand-checked list, not a proof, and it only sees routines the disassembly has
a label for.

## Symbols

Upstream's symbol addresses are for 9.4.0.
[`tools/match/derive_symbols.py`](../tools/match/derive_symbols.py) reads the
9.4.2 address of each symbol from the ROM at the places a function refers to
it. A unit test requires that a name has one address wherever it is used.
This project's own C and upstream's C name things independently, so the test
checks each family separately.
