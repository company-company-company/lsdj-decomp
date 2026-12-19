# lsdj-decomp

A byte-matching decompilation of Little Sound Dj 9.4.2 for Game Boy.

This is an independent project. It is not affiliated with or endorsed by
Johan Kotlinski, the author of Little Sound Dj.

The tracked source is the work that cannot be recovered mechanically from the
ROM: symbol maps, semantic constants, data/code boundaries, tooling, and
documentation. Generated assembly stays out of Git. Given the owner's local
ROM, `make compare` regenerates the assembly and produces a byte-for-byte
identical 1 MiB image. Accepted C translations are compiled, checked against
that ROM, materialized into ignored RGBDS includes, and substituted into the
generated banks, so the exact build actually depends on the recovered C.

## Quick start

You need your own copy of the LSDj 9.4.2 ROM, RGBDS 1.0.1, Make, Python 3 and
a C compiler to build the period toolchain. The ROM is not in this repository.

```sh
cp /path/to/lsdj9_4_2.gb baserom.gb
bash tools/toolchain/build_native295.sh   # once: builds GBDK 2.95 / SDCC 2.2.1
make verify-rom
make compare
```

`make compare` passes only when the rebuilt ROM is identical to yours. The
build has been validated on arm64 macOS only.

What is done: 660 functions are compiled from C and checked byte for byte.
What is not: the rest of the ROM is still labelled assembly and data, and 340
of the 660 depend on post-compile lowering passes (see Status).

Source: https://github.com/company-company-company/lsdj-decomp
Community: https://discord.companycompany.company

## Status

- Exact 9.4.2 reconstruction: **passing**
- Curated ROM and RAM symbol maps are retained; generated label counts change
  as matching C replaces assembly ranges.
- Matching C: **660 real functions / 108,545 bytes byte-match**
  (320 functions / 22,576 bytes come straight from the compiler; the other
  340 / 85,969 bytes also need the post-compile lowering passes described
  below. Measured 2026-12-18 with every pass switched off. The original
  Windows compiler built 519 of the 660 in that run and produced the same
  bytes as the native rebuild for all 519.)
- Why passes are needed: the upstream project
  [`gmoben/lsdj-decompiled`](https://github.com/gmoben/lsdj-decompiled) found
  that LSDj was built with a GBDK 2.95 whose compiler tracked the accumulator
  and removed reloads, dead stores and jump trampolines that stock SDCC 2.2.1
  leaves in. No stock compiler reproduces the ROM. Upstream models that
  compiler with one uniform rule set; this repository still selects passes per
  function, and moving to the uniform model is the current work.
- Reachability: the existing **100.0% label-seeded trace statistic is not
  a completion measure**; it also seeds data labels, so its code/data
  denominator still needs an audit.
- Version audit: **all 7,545 inherited 9.4.0 symbols retained in 9.4.2 are
  address-verified; one false padding label removed**

The symbol baseline was ported from the MIT-licensed pret-style LSDj 9.4.0
project `gmoben/lsdj-decompiled`. Its layout generates 9.4.2 exactly, but
inherited semantic names still require a 9.4.2 behavior audit. See
[`docs/PROVENANCE.md`](docs/PROVENANCE.md).

The [song format and playback specification](docs/LSDJ_FORMAT_AND_AUDIO_SPEC.md)
covers save files, song data and the sound engine.

## Supply the ROM

The ROM is Johan Kotlinski's work and is never committed.

```sh
cp /path/to/lsdj9_4_2.gb baserom.gb
```

Expected SHA-1:

```text
200fe7ffb1b7933de32bb6b528d97457ee6a6558
```

## Build and verify

Requires RGBDS 1.0.1, Make, Python 3, and the project-local native GBDK build
described below (currently validated on arm64 macOS).

```sh
make verify-rom   # verify the private input ROM
make carve        # regenerate labelled assembly from ROM + tracked metadata
make compare      # build and require an exact byte match
make sym          # debugger symbols, including named RAM/SRAM
make progress     # bank-aware reachability and remaining code-like bytes
```

When auditing the imported 9.4.0 semantic map, keep the two private ROMs and
the upstream checkout outside this repository and run:

```sh
make version-audit \
  LSDJ940_ROM=/path/to/lsdj9_4_0.gb \
  LSDJ940_SYMBOLS=/path/to/lsdj-decompiled/src
```

The audit maps labels with exact byte anchors and reports changed regions that
still require instruction/control-flow analysis.

`make compare` is the invariant and must pass on every commit.

## Phases

1. **Matching assembly baseline:** complete. The generated RGBDS source is the
   exact oracle for later work.
2. **9.4.2 audit:** verify inherited names and document version deltas. The
   bank-aware tracer now has no unexplained code-like bytes.
3. **Matching C toolchain spike:** complete. The known GBDK 2.95 / SDCC 2.2.1
   compiler runs locally and the link-aware byte oracle is proven. The
   accepted inventory now matches
   108,545 bytes at their ROM addresses.
4. **Function-by-function C decompilation:** replace assembly with maintainable
   C only when the compiled bytes match the oracle.
5. **Shiftability:** replace remaining absolute placement assumptions after
   matching is complete.

This is the same core discipline used by matching-decomp projects: bootstrap
an exact build, peel bounded targets, use a per-function byte-diff oracle, and
keep uncertain hypotheses separate from facts.

## Repository layout

```text
symbols/       per-bank curated ROM symbol maps
constants/     named WRAM, HRAM, SRAM, screens, and song structures
include/       Game Boy hardware definitions
tools/         coverage, disassembly, generation, and verification tools
src/           generated locally; ignored by Git
docs/          current facts, handoff, provenance, and unknowns
vendor/        attributed 9.4.0 reference documentation
```

The project's tooling and imported symbol maps are MIT-licensed. The native
toolchain patch retains the corresponding upstream-source notices described
in `docs/PROVENANCE.md`. The repository license does not cover the LSDj ROM.

## Matching-C tools

The native compiler payload is deliberately ignored. Build it manually once:

```sh
bash tools/toolchain/build_native295.sh
make match-c
make compare
```

The pinned historical source has narrowly scoped host-portability patches;
the compiler, preprocessor, and assembler all run natively. The 76-function
baseline passed twice in 1.19 and 0.87 seconds before four more length controls
were accepted. See `docs/luna-native-build.md` for provenance and build details.
The original Windows toolchain remains available for independent comparisons:

```sh
tools/toolchain/fetch_gbdk295.sh
tools/toolchain/sdcc295 --version  # SDCC 2.2.1, gbz80
make match-smoke                  # compile + assemble + extract one function
make match-c                      # verify every accepted exact-C function
make match-string-length          # exact real-function ROM comparison
make match-synth-wrap-index       # second exact real-function comparison
make match-oam-wrappers           # seven exact OAM helpers
```

The Windows wrappers use `wine` when installed and automatically use CrossOver on
macOS when available. `tools/match/match_function.py` can drive SDCC directly
or the period GBDK `lcc` frontend; `--driver native` runs the native pipeline.
It applies ASxxxx word and low/high-byte
relocation records at the requested address, then compares a compiled function
with the reference ROM or searches for its exact byte sequence.

`tools/match/functions.json` is the authoritative exact-C inventory. Its
verifier rejects duplicate/overlapping entries, checks declared sizes against
compiler output, and requires every entry to match the private reference ROM.
The resulting `build/matched/*.inc` files are generated compiler artifacts,
not hand-maintained source; the carver inserts them at the declared ROM ranges
before the ordinary RGBDS link and full-image comparison.

Some entries select `fold_constant_stores`: a conservative assembly optimizer
reuses numeric literals in A only across direct DE-addressed stores and DE
loads. Labels, reads, calls, branches, directives, and unknown instructions
stop propagation. `python3 tools/match/test_store_literals.py` checks those
boundaries. `ResetWorkState` additionally selects SDCC's documented `--nogcse`
flag because its global optimizer crashes on the recovered pointer assignments.
These settings establish reproducible matching output; the original private
compiler configuration is still unknown.

The instrument-screen work also uses `fold_conditional_trampolines`: it removes
only an intermediate numeric label referenced by its one conditional jump.
Labels with other references are retained. Run all tooling regressions with
`python3 -m unittest discover -s tools/match -p 'test_*.py'`.
