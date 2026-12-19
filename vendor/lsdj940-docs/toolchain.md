# Toolchain recovery (Track 2 spike)

Status of the prerequisite for a **matching C decompilation**: pinning the exact
compiler LSDj was built with and proving we can reproduce its output byte-for-byte.

See [`AGENTS.md`](../AGENTS.md) → *Strategy* for why this gates Track 2.

## TL;DR

| Question | Answer |
|----------|--------|
| What compiled LSDj? | **GBDK 2.95** → **SDCC 2.2.1** (`gbz80` target), default `asxxxx` assembler/linker |
| Can we run it today? | **Yes** — the period `sdcc.exe` runs under **Wine** (32-bit PE) |
| Can we reproduce its codegen? | **Yes** — C → SDCC 2.2.1 asm → bytes, via `tools/match/match_function.py` |
| Matched a real LSDj function yet? | **Yes** — `StringLength` matches all 55 bytes at 9.4.2 bank 0 `$36cf` |
| Go/no-go on Track 2? | **Go, incrementally.** Keep the exact assembly baseline and accept C one matching function at a time |

## What we confirmed

- LSDj's own manual credits "The Game Boy Developer's Kit (GBDK)" and thanks
  Michael Hope (GBDK/SDCC author). GBDK 2.95 (2000) bundles SDCC 2.2.1.
- Running the period compiler prints:
  `SDCC : gbz80/z80 2.2.1 (UNIX)`.
- GBDK 2.95 ships both `asxxxx` (default `as-gbz80`/`link-gbz80`) and `rgbds`
  output libs. LSDj was almost certainly built with the default `asxxxx`
  toolchain, so the match harness uses that path (not RGBDS) for fidelity.

Example — SDCC 2.2.1 codegen for `unsigned char add8(unsigned char a, unsigned char b)`:

```
_add8:
    push bc
    lda  hl,8(sp)
    ld   a,(hl+)
    add  a,(hl)
    ld   c,a
    ld   e,c
    pop  bc
    ret            ; bytes: C5 F8 08 2A 86 4F 59 C1 C9
```

## How to run it

```sh
# 1. Fetch the period toolchain into ./toolchain (git-ignored). Needs git + wine.
tools/toolchain/fetch_gbdk295.sh

# 2. Confirm the compiler runs.
tools/toolchain/sdcc295 --version            # -> SDCC : gbz80/z80 2.2.1

# 3. Compile a C function and compare against the ROM.
tools/match/match_function.py --c tools/match/examples/add8.c --func add8 --search
tools/match/match_function.py --c FILE --func NAME --offset 0xABCD   # diff at offset
```

### Wine quirks (handled by the wrappers)

- `sdcpp`/`as-gbz80` must be discoverable → the bin dir is added via `WINEPATH`.
- SDCC 2.2.1 writes its temp file at the **current drive's root**, so the tools
  must run from Wine's writable `C:` drive, or you get
  `sdcpp: \s??.: undocumented I/O error`. The wrappers `cd` into `drive_c`.
- File arguments are resolved to absolute paths before the directory switch.

## How the match harness works

`tools/match/match_function.py`:

```
file.c --[sdcc -mgbz80 -S]--> file.asm --[as-gbz80 -l]--> file.lst + file.o
       -> parse code bytes and ASxxxx relocation records
       -> place the function at the requested ROM address
       -> diff vs ROM@offset   (--offset)
       -> or scan whole ROM    (--search)
```

It is validated end-to-end: expected synthetic bytes are asserted, the
MISMATCH path returns failure, and `--search` scans all 64 banks (reporting
`bank $NN:$ADDR` hits). Same-area relocations are applied automatically;
external addresses are supplied explicitly with repeatable
`--symbol NAME=ADDRESS` options.

## What's still unknown (blockers to a real match)

1. **Exact compiler flags.** Memory model (`--model-small` vs `--model-medium`),
   `--stack-auto`, optimization/allocation flags, and any LSDj-specific defines
   all change codegen. We must discover the flags LSDj actually used.
2. **"Modified" GBDK.** Johan may have patched GBDK/SDCC locally. The rbong
   mirror is our best lead; whether it is bit-identical to LSDj's build is
   unverified.
3. **Bank / link layout.** Matching a whole translation unit requires
   reproducing `as-gbz80`/`link-gbz80` area placement and function ordering.
4. **Translation-unit reconstruction.** Per-function placement is proven, but
   whole units still require reproducing original area ordering and link layout.

## Next steps

- [x] Match one real routine exactly (`StringLength`, 55/55 bytes).
- [x] Relocate internal and named external references in the byte oracle.
- [ ] Match the next small non-leaf routine using explicit symbol addresses.
- [ ] Reconstruct translation-unit ordering only after multiple functions prove
      the source and flags.

## References

- GBDK 2.95 mirror: <https://github.com/rbong/gbdk> (`gbdk-2.95/`)
- SDCC: <https://sdcc.sourceforge.net/>
- Matching-decomp methodology (C via original compiler): pret `pokeemerald`.
