# Luna native GBDK 2.95 compiler build

This is an experimental macOS-native build of the bundled SDCC-era compiler
used by the byte-matching decomp sidecar. It is not a byte-match result and
has not been validated against the Windows compiler.

The reproducible manual entry point is
`tools/toolchain/build_native295.sh`. It is project-local and never runs from
a hook, timer, job, or install step. It clones only when the ignored source
checkout is absent, verifies commit `42b070e5e9df52359edf46ce40c3095e8ea163ef`,
accepts only pristine or exactly-patched tracked state, and allows untracked
build outputs. It must be run manually; it was syntax-checked with `bash -n`
but was not executed in this update.

For isolated reproduction, `GBDK_295_NATIVE_SOURCE` overrides only the source
checkout path; the expected repository commit guard remains mandatory.

## Source

- Checkout: `toolchain/gbdk-2.95-source`
- Tag/source commit: `gbdk-2.95`, `42b070e5e9df52359edf46ce40c3095e8ea163ef`
- Original maintainer source: `juju.nz/src/juju/gbdk-releases.git`
- Configure: `CC='clang -std=gnu89' ./configure --disable-mcs51-port --disable-avr-port`

## Compatibility patch

`tools/toolchain/native-295.patch` is generated mechanically from the eleven
tracked source-file diffs in the nested checkout. `git apply --reverse --check`
passes against that checkout. The changes only adapt
the old flex and ASxxxx interfaces to current macOS headers/tools:

- suppress flex's generated `yylineno` definition and `unistd.h` include;
- replace the removed `YY_PROTO` declaration with an ANSI prototype;
- map composite `_NO_GC` `GC_malloc(size)` to `calloc(1, size)` in all three
  native headers, while leaving atomic allocation and realloc unchanged;
- rename ASxxxx's private `getline` function to `as_getline` to avoid the
  macOS libc `getline` declaration collision;
- use `%lx`/`%lo` for `unsigned long` hexadecimal/octal literal scans on
  LP64 hosts while retaining decimal `atol` parsing;
- preserve modeled 32-bit Windows unsigned conversion for in-range doubles,
  including negative values, through a signed-64-bit intermediate;
- register `emitStaticSeg` extern symbols in `externs` before continuing, so
  `printExterns` emits the required assembly globals without allocating or
  emitting storage;
- retain the compiler's lexer/parser behavior and code generation unchanged.

## Reproducible native build

From `toolchain/gbdk-2.95-source/sdcc`:

```sh
make -C src PORTS=z80 LIBGC= LIBS=-lm CFLAGS='-O2 -g -std=gnu89 -D_NO_GC -I. -I.. -I../.. -Wno-implicit-function-declaration -Wno-int-conversion'
```

Result: successful native link at `toolchain/gbdk-2.95-source/sdcc/bin/sdcc`.

The calloc compatibility change was then rebuilt with `make -B` using the
same command. The first diagnostic trial was run as:

```sh
../../../toolchain/gbdk-2.95-source/sdcc/bin/sdcc -mgbz80 --c1mode --nogcse unit.c native-zero.asm
```

It exited 0 and did not reproduce the `SDCCicode.c:777`
`isOperandLiteral(left)` assertion. This was a native smoke result only; no
matcher acceptance or Windows compiler validation was performed.

After the native preprocessor was available, the broader native probe reached
69 of 76 functions (49 in the initial direct-`--c1mode` phase, then 20 more
with preprocessing) before 7 failures: `ResetWorkState` lines 855->857,
`ClearSprites` 012 bad address, `SetSpriteY` fc->0, and four lookup functions
missing `const extern` handling. The external-const issue is separate and was
not changed here.

The follow-on native probe accepted the first 49 functions in 1.2 seconds,
then stopped at `instrument_new_synth` because direct `--c1mode` input is raw
C and does not preprocess `#define` directives. This is why the bundled
native `sdcpp` path is being built; the coordinator may separately test
`clang -E -P -undef -nostdinc` as a diagnostic, but that is not the baseline.

## Native ASxxxx assembler

The release source’s legacy ASxxxx build is at
`toolchain/gbdk-2.95-source/sdcc/as/z80/Makefile`. The native Game Boy target
was built without rebuilding SDCC:

Working directory: `toolchain/gbdk-2.95-source/sdcc/as`.

```sh
make -B -C z80 _as-gbz80 E= BUILDDIR=../../bin/ CC='clang -std=gnu89' CPP='clang -std=gnu89 -E' CPPFLAGS='-I. -I../.. -I../../support' CFLAGS='-O2 -g -std=gnu89 -DGAMEBOY -DSDK -DINDEXLIB -DMLH_MAP -DUNIX -funsigned-char -I. -I../.. -I../../support -Wno-implicit-function-declaration -Wno-int-conversion'
```

The resulting native arm64 executable is
`toolchain/gbdk-2.95-source/sdcc/bin/as-gbz80`, reporting ASxxxx V01.75.
It preserves the legacy ASxxxx relocatable object format and was not replaced
with a modern assembler.

Native assembler smoke test, using distinct outputs:

```sh
../../../toolchain/gbdk-2.95-source/sdcc/bin/as-gbz80 \
  -lop native-zero-as native-zero.asm
```

Run from `build/diagnostics/kit-first`; it exited 0 and produced
`native-zero-as.ASM` and `native-zero-as.lst`. No Windows tools were run.

The build emits legacy-source warnings, including pointer/integer casts,
deprecated non-prototype declarations, one-bit bit-field assignments, and
deprecated temporary-file APIs. These were not broadly rewritten because
doing so could alter ABI or compiler behavior.

## Native preprocessor

The bundled native preprocessor was built from `support/cpp` without changing
the compiler or assembler sources:

Working directory: `toolchain/gbdk-2.95-source/sdcc`.

```sh
make -B -C support/cpp CC='clang -std=gnu89' CPP='clang -std=gnu89 -E' CPPFLAGS='-I. -I../.. -D_FORASXXXX_ -DHAVE_STRERROR' CFLAGS='-O2 -g -std=gnu89 -I. -I../.. -DHAVE_STRERROR -Wno-implicit-function-declaration -Wno-int-conversion'
```

Result: native arm64 `toolchain/gbdk-2.95-source/sdcc/bin/sdcpp`.
Compatibility-only changes were `<malloc.h>` to `<stdlib.h>` and restoration
of the guarded legacy `enum reg_class` definition needed by current Clang.

The composite allocation compatibility is now implemented: `_NO_GC`
`GC_malloc(size)` uses `calloc(1, size)` in all three headers; atomic
allocation and realloc remain unchanged.

The LP64 literal fixes in `src/SDCCval.c` were rebuilt with the native SDCC
command above. Focused literal probes for `-4`, `0xdd00`, `0xdd04`, `0xdd08`,
`0xd0`, and `0xffffffff` completed twice with exit status 0; the two emitted
assembly files were byte-identical. No broad validation or Windows compiler
run was performed.

The latest native validation passed all 76/76 functions twice: 1.188 seconds
and 0.869 seconds, with all functions exact. The driver now uses the native
SDCC, native ASxxxx assembler, and native `sdcpp` in a separate temporary
workspace. The native compiler must not be rebuilt while that fleet is using
it. Candidate constant-qualification behavior was not changed.

## Fresh isolated reproduction

The script was run manually with `GBDK_295_NATIVE_SOURCE` set to the fresh
project-local checkout `toolchain/native-repro.Q7Nucw/source`. Configure,
native SDCC, native ASxxxx, and native `sdcpp` all built successfully. Fresh
binary checks reported SDCC 2.2.1 and ASxxxx V01.75; this `sdcpp` build does
not implement a `--version` option and reported `Invalid option` for that
probe.

With `GBDK_295_NATIVE` pointed at that fresh `source/sdcc` tree, the manifest
verifier ran without `--output-dir` or compare and passed 82/82 functions,
5666 bytes exact, across 82 serial translation-unit builds. Logs remain at
`toolchain/native-repro.Q7Nucw/build.log`, `versions.log`, and
`manifest.log`.

No Wine/LCC/SDCC.exe execution, comparison, or Windows compiler test was run.
