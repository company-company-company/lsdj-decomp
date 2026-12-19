# Provenance

The symbol maps, semantic constants, hardware include, and reference documents
under `vendor/lsdj940-docs/` originate in
[`gmoben/lsdj-decompiled`](https://github.com/gmoben/lsdj-decompiled), an
MIT-licensed pret-style disassembly of LSDj 9.4.0. Its copyright and license are
preserved in the repository `LICENSE`.

They are a porting baseline, not automatic proof about 9.4.2. A symbol becomes
a 9.4.2 fact only after its address and behavior survive the current-ROM audit.
The first compatibility test generated all 13 program banks from the owner's
9.4.2 ROM using the 9.4.0 maps. After excluding dot-local bank-zero names from
ROMX global imports, RGBDS reproduced the 9.4.2 ROM byte-for-byte. This proves
layout compatibility sufficient for generation; it does not by itself prove
every inherited semantic name.

The private reference ROM is not derived from that repository and is never
committed.

## Native historical toolchain

`tools/toolchain/native-295.patch` modifies third-party compiler, preprocessor,
and assembler sources from Michael Hope's historical release archive:
`https://juju.nz/src/juju/gbdk-releases.git`, tag `gbdk-2.95`, commit
`42b070e5e9df52359edf46ce40c3095e8ea163ef`. The patch is not covered by a
blanket claim that all repository content originated under MIT. Upstream
copyright and license notices apply to the corresponding patched sources;
the fetched SDCC tree includes its GPLv2 COPYING file, the preprocessor
headers state GPLv2-or-later, and ASxxxx retains its original author notices.
Full third-party source and binaries remain in ignored `toolchain/`.

The patch adapts host interfaces and allocation/literal behavior, and emits
missing external declarations. It does not replace optimizer decisions with
ROM bytes. The native pipeline passed all 76 accepted baseline functions
byte-for-byte, twice, before additional C functions were registered.

## Compiler model and vendored C

`tools/match/lsdj.peep`, `tools/match/peep.py`, `tools/match/test_peep.py`
and the pipeline in `tools/match/model.py` come from
[`gmoben/lsdj-decompiled`](https://github.com/gmoben/lsdj-decompiled) (MIT),
at the commit recorded in `vendor/lsdj-decompiled/UPSTREAM_COMMIT`. So do the
code-generation changes in `tools/toolchain/native-295.patch` (no temporary
for a call result assigned to a global, and the `LSDJ_ALLOC` allocator
directives) and the zero-filled bit vector fix.

`vendor/lsdj-decompiled/c/` is upstream's C tree for LSDj 9.4.0, unmodified,
with its license in `vendor/lsdj-decompiled/LICENSE`. 97 inventory entries use
it unmodified, and three more use an edited copy of one unit each
(`tools/match/candidates/v942_*.c`) where 9.4.2 changed the function. Their symbol addresses were derived again from the 9.4.2 ROM.

Added here: the nonbanked default switch, two memory-safety fixes and a negative-literal
fix in the original SDCC source, the 9.4.2 symbol derivation, and the inventory.
