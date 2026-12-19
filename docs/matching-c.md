# Matching-C track

## Verified toolchain

The historical gbz80 data model has **8-bit `char` and `short`, 16-bit `int`
and pointers, and 32-bit `long`** (sdcc/src/z80/main.c port size table).
An `unsigned short` cast does not widen a byte on this compiler. Existing
accepted candidates use `unsigned int` for 16-bit arithmetic.

LSDj identifies GBDK as its build environment. GBDK 2.95 bundles SDCC 2.2.1
for the `gbz80` target. The pinned legacy tree is fetched from the rbong GBDK
mirror into ignored `toolchain/gbdk-2.95`.

On this Mac, the 32-bit Windows compiler runs through CrossOver and reports:

```text
SDCC : gbz80/z80 2.2.1 ` (UNIX)
```

The complete link-aware pipeline is live:

```text
C -> sdcc.exe -mgbz80 -S -> asxxxx assembly
  -> as-gbz80.exe listing + relocation records
  -> place function at its ROM address -> exact ROM comparison
```

`make match-smoke` compiles the synthetic `add8` function to the expected nine
bytes (`c5 f8 08 2a 86 4f 59 c1 c9`). This proves the compiler, assembler,
boundary extraction, and local compatibility runtime. It does not yet prove
that the exact private LSDj compiler patches and flags have been recovered.

The first real function now matches. This source:

```c
int StringLength(const char *text) nonbanked {
    int length;

    length = 0;
    while (*text++) {
        length++;
    }
    return length;
}
```

compiles to all 55 bytes of `StringLength` at bank 0 `$36cf`. The `nonbanked`
calling convention is essential: it changes the argument stack offset from 11
to the ROM's 7. The function contains two absolute jumps to local labels.
ASxxxx emits those operands relative to `_CODE`; the matcher now reads the
object's relocation records and applies the actual area base before comparing.
This is a true linked-byte match, not a comparison that ignores relocation
bytes.

The second real function is the 12-byte `SynthWrapIndex32` at bank 29 `$58da`:

```c
unsigned char SynthWrapIndex32(unsigned char index) nonbanked {
    return (unsigned char)(index + 1) & (unsigned char)0x1f;
}
```

The period compiler initially emits a redundant `ld c,a; ld a,c` before the
mask. A narrowly scoped additional peephole rule removes that pair only when
it is immediately followed by `and a,%1`. With that rule, the compiled bytes
are exactly `c5 f8 04 7e c6 01 e6 1f 4f 59 c1 c9`, identical to the ROM. The
C source and linked bytes are established; whether the original project used
this same additional peephole rule remains a build-configuration hypothesis.

Seven bank-0 OAM helpers add another 235 exact bytes. Four compile from the
same direct source pattern:

```c
extern void SetOAMByte(unsigned int offset, unsigned char value) nonbanked;

void ClearSpriteY(unsigned char sprite) nonbanked {
    SetOAMByte(sprite * 4 + 12, 0);
}
```

`SetSpriteTile3` and `SetSpriteTile4` use offset `sprite * 4 + 14` and values
3 and 4 respectively; `SetSpriteAttr` uses offset `sprite * 4 + 15` and passes
through its second argument. `make match-oam-wrappers` resolves the external
call to `SetOAMByte` at `$3151` and matches all 23 bytes of each function at
`$319b`, `$3219`, `$3230`, and `$3247`. The shared peephole file has a narrowly
scoped `add a,%1` rule for the redundant register round trip generated before
the constant offset. The fifth, `SetSpriteX` at `$31b2`, computes both the OAM
offset and screen X coordinate from its arguments and matches all 46 bytes;
an equivalent narrow rule removes the compiler's `ld b,a; ld a,b` round trip.
`SetSpriteY` at `$31e0` matches another 57 bytes. Its off-screen case first
sets the row to unsigned `-4`, then applies the ordinary `row * 8 + 32`
coordinate transform, which wraps the final OAM Y byte to zero. This exact
source also exercises both narrow `add` peephole rules.
`PositionWavSprites` at `$3173` is a 40-byte straight-line helper that calls
`SetOAMByte` three times to put sprites 0, 1, and 2 at Y coordinate `$68`; its
direct C source matches without any additional compiler rule.

Two array lookup helpers match 18 bytes each without extra peepholes:
`SongHexDigit` at bank 7 `$672a` indexes the same-bank `SongHexDigits` table,
and `InstrHGetTableUsed` at bank 31 `$4f1c` indexes the WRAM `TableUsed`
array. Together they exercise named relocation to both ROM and RAM data.
`FileGetNameChar` at bank 28 `$4335` adds a bounds check and a call to
`DebugTrap` before the same array-lookup pattern; all 29 bytes match.
`InstrHMarkTableUsed` at bank 31 `$4f04` conditionally stores 1 in the same
WRAM array and matches 24 bytes. The latter uses a specific peephole proving
that the index already in A remains live across `cp #$20` and the conditional
jump, avoiding a redundant stack reload.

`FileUpgradeClampNibble` at bank 28 `$6a57` matches all 27 bytes. It masks the
low nibble, subtracts one from the original byte only when that nibble exceeds
one, and returns the selected result through a common tail. Expressing the two
branches as assignments to a local result—not early returns—is what reproduces
the ROM's shared return path.

The matcher supports native SDCC, Windows SDCC directly, and GBDK's period
`lcc` driver. Accepted targets now select `native`; `lcc` remains available
for independent Windows comparisons and supplies the original include paths, compiler
options, and assembler invocation. Besides 16-bit relocations, the parser
handles ASxxxx's two-byte relocation objects for `<label` and `>label`; these
collapse to one linked output byte. `make match-smoke` proves that path by
placing a function with adjacent constant data at logical address `$1234` and
asserting the resulting `$1246` low/high pointer bytes.

The relocation parser is deliberately scoped to the bundled assembler's `XL`
object format and same-area or named-external references; it is not a general
ASxxxx linker. Relocation-bearing search candidates must be anchored with
`--offset` or `--address`, because their bytes depend on their link address.
The matcher rejects an unanchored search rather than searching incorrectly
linked base-zero bytes.

Accepted translations are registered in `tools/match/functions.json`; run
`make match-c` to compile and compare the entire inventory. The manifest is
also the source of truth for the function and byte totals, preventing status
counts from drifting away from the reproducible match evidence.

This is part of the real ROM build, not a side-channel report. A successful
manifest run writes ignored `build/matched/Function.inc` files from the linked
compiler bytes. The bank carver replaces each declared ROM range with its
generated include, and `make compare` then assembles those bytes as part of the
normal RGBDS image. Changing accepted C invalidates the manifest stamp,
recompiles it, and must still survive the full 1 MiB exact comparison.

Within a single verification run, identical translation units are compiled
once and reused for separate per-function relocations and comparisons. The
key includes source and peephole contents, driver, flags, and transformations. There
is no persistent cache; preprocessing markers and unrecognized flags disable
reuse, and changed inputs abort verification. `verify_manifest.py --no-cache`
forces separate compilation for every entry. The 59-function baseline passed
with 30 translation-unit builds and the same byte-identical full ROM.

For a single mismatching target, use `python3 tools/match/diagnose.py NAME`
with `--manifest tools/match/investigations.json` for unaccepted drafts.
This preserves fixed compiler artifacts and an instruction-level report under
ignored `build/diagnostics/`. The report counts edit groups independently of
the raw size difference. Local branch operands are normalized only for diff
alignment: acceptance still requires every byte to match. `--replay DIRECTORY`
reprints saved evidence without claiming to verify the current source.
The manifest accepts driver `lcc` (default), `sdcc`, or `native`, with
driver-specific known flags for conservative per-run reuse. Verification
remains serial. Native diagnostics use unique temporary directories and can
run independently; Windows compilation must remain globally serial because
of shared legacy temporary files.

## Matching rule

`ClearSprites012` at bank 0 `$30da` adds 15 exact bytes. Three direct stores
clear OAM Y at `$dd00`, `$dd04`, and `$dd08`. `ClearMarkerSprites` at `$30e9`
adds 104 bytes: it hides eight marker and eight cursor sprites, resets eight
marker attributes, and marks OAM dirty. `ResetWorkState` at `$3a25` adds
855 bytes of playback/editor initialization, with named channel-pointer
relocations and the original ordered stores.

These three use `--fold-constant-stores`, which reuses numeric literal A
values only across `ld (de),a` and immediate `ld de` instructions. It stops
at every label, memory read, control transfer, directive, or unknown operation.
The reset routine additionally needs `--flag=-Wf--nogcse`; default global CSE
crashes in the period compiler on named-pointer assignments. Both settings
are explicit in the manifest and feed the full-image build. The original
compiler's optimization configuration remains unknown.

Disabling global CSE also makes `InstrCheckFieldOption` (33 bytes) match:
the selected field equals the type's field count minus one. Four adjacent
instrument helpers add 87 bytes for byte-9 access/testing and reading/setting
byte 6's table-enable bit. Their additional peephole rules remove only the
E-to-C-to-E copy around one-byte stack cleanup and the A-to-C-to-A copy before
pushing AF. Neither removed copy changes flags or a value. The inventory is
139 functions / 9,718 bytes; all are substituted into the generated ROM.

The instrument-screen group now includes field highlighting, flag changes,
synth vacancy checks/search, and allocation of synths and tables. Its source
uses explicit table-base pointer casts, a word-address bank-call ABI, and
`sfr` palette declarations where those forms reproduce the original code.
The optional conditional-trampoline pass has reference-count guards and
exhaustive condition/flag tests; it never imports target bytes into the source.

The 384-byte synth-clone routine now matches too. Two block-local byte values
preserve the reference's separate copy-loop temporaries. Its addresses are
16-bit integers: parameter offsets explicitly cast `$beb2` to that width;
waveform addresses are built as assignment, shift, then OR. Those source
forms reproduce the original 19-byte frame and instruction sequence without
the compiler failure seen in the earlier pointer-expression draft.

The optional `--fold-conditional-hl-reloads` pass removes only an unchanged
immediate HL reload after `ld a,(hl)`, an immediate comparison, and a
conditional jump. A numeric label between the jump and reload is allowed
only when its definition is its sole occurrence in the assembly. Seven tests
cover conditions, incoming references, duplicate labels, side effects,
different addresses, public labels, comments, and 4,096 executions comparing
registers, flags, and memory. It is enabled only for the
forward instrument search. Previous/next navigation, field-palette reset,
byte-8 controls, and table-mode changes are accepted C as well.

Matching with the period compiler can reproduce its code-generation bugs.
In the table allocator, `(old & 0xd0) | table` emits a sequence that discards
the masked operand and writes only `table`, exactly as the reference ROM does.
The source comment records this distinction between C-level evaluation and
the actual generated program.

A C translation may replace a function only when its assembled bytes exactly
match that function in the 9.4.2 ROM. Partial similarity and behavioral
equivalence are useful research results but are not a match.

Table-number controls, gated field renderers, row-14 rendering, distortion
names, and encoded-byte accessors now match through bank 3 `$4b5d`. The row
renderer uses opt-in `--fold-conditional-a-reloads`, which removes a repeated
register-to-A copy only across an immediate comparison, a conditional jump,
and optionally an unreferenced numeric label. Six tests include all byte
values, comparison edges, branch conditions, adjacent comparison chains,
incoming references, and barriers. The trampoline pass now supports either
short or long conditional/skip encodings, with all combinations tested.

Speed-mode selection, next/previous navigation, the type-minus-two helper,
two adjacent speed-flag controls, and signed-byte rendering now match through
bank 3 `$4d14`. The setter's signed-byte conversion preserves the original
register allocation while avoiding the legacy compiler's broken combined OR
expression. The two flag controls use word-address bank-call arguments to
reproduce their one-byte stack frame. Native peepholes forward stack values,
remove a redundant zero load after XOR, and avoid reloading A before a push;
four execution tests compare registers, flags, and memory across the actual
rule bodies. Navigation functions use separate translation units because
reused compiler-local labels conservatively disable trampoline folding.

The next instrument renderer begins at bank 3 `$4d15`. Continue through
the instrument screen, then the remaining program banks, accepting each C
replacement only after exact compilation and the full-image gate. The
code/data reachability audit also remains open; reconstructed assembly and
green comparison alone do not establish a completed C decompilation.
