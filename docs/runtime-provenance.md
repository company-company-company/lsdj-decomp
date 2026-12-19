# GBDK 2.95 runtime provenance

LSDj 9.4.2 contains identifiable pieces of the period GBDK 2.95 runtime. Six
bounded ROM ranges, comprising 23 routine entries and 448 bytes, are
instruction-identical to the corresponding GBDK assembly after ordinary link
relocation. `tools/runtime_provenance.json` records the exact ROM boundaries,
SHA-256 digests, upstream paths, and source-file digests. Verify the private ROM
alone with `make verify-runtime`; add `GBDK_295=toolchain/gbdk-2.95` to verify
the locally fetched upstream files too.

The upstream identity is the `gbdk-2.95` import at rbong/gbdk commit
`5c1d4a6b81ddbf2c24cad7d8505720f1289747c2`. The string implementation credits
Michael Hope and Pascal Felber in its historical source. This repository does
not copy those source files: the 2.95 mirror has no authoritative license file,
and historical descriptions of the runtime's intended license are ambiguous.
The hashes establish provenance without silently assigning an unsupported
license to copied code.

The verified ranges cover `display_off`; the signed/unsigned division wrappers
through `DivModU8`; `strcpy`, `memcpy`, and `strcmp`; the multiply runtime;
`set_bkg_palette`; and the delay runtime. Two similar-looking areas are
deliberately excluded: LSDj's `DivModU16`/`DivStep` implementation factors and
unrolls all 16 division steps, and its `joypad` routine fuses two upstream entry
points. They are LSDj-specific variants, not stock-library matches.
