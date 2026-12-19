---
title: "Ten Functions That Were One: Decompiling Little Sound Dj 9.4.2"
date: 2026-12-18
summary: A decompilation of Little Sound Dj 9.4.2 for Game Boy. 687 functions in C, all compiled through one model of the original compiler, and a build that reproduces the original ROM byte for byte.
image: /media/lsdj-decomp-nfo.png
alt: The lsdj-decomp release NFO, a text release sheet with a slanted LSDJ logo
---

The list said seventeen things were left.

Ten of them had names like `InstrParamKit` and `InstrParamByte8`. Each had been drafted as its own small C function, and each draft produced the right bytes. None could be accepted, because none of them was a function.

They were the cases of one switch statement. The function around them starts at `$541f` in bank 3 and ends 9,820 bytes later. It handles every button press on the instrument screen, for every instrument type, in one stack frame. The address I had been treating as its start was its jump table.

Once it was written as one function and compiled to the same bytes as the ROM, ten entries came off the list at once.

## What is this?

[Little Sound Dj](https://www.littlesounddj.com) is Johan Kotlinski's music tracker for the Game Boy. People have been writing and performing music with it for more than twenty years.

[lsdj-decomp](https://github.com/company-company-company/lsdj-decomp) is a decompilation of version 9.4.2. It contains 687 functions in C, 142,092 bytes of the program. As far as I can tell, that is every function that was written in C. You supply your own ROM. The build compiles the C with the same generation of compiler the original used (GBDK 2.95, SDCC 2.2.1), drops it into the rest of the program, and links a new ROM. `make compare` fails unless that ROM is identical to yours, byte for byte.

The ROM is not in the repository and never will be. It is Kotlinski's work, he still sells it, and you should buy it from him. This project is independent and is not affiliated with or endorsed by him.

## Why do this?

Chiptunes can write song files that Little Sound Dj opens. To do that properly I needed to know exactly what the save format means, and reading someone else's summary of it kept leaving gaps. The decompilation started as the way to close them. The repository includes a written specification of the save files, song data and sound engine that came out of that.

## How close is the C to the original?

Every one of the 687 functions is compiled and compared against the ROM on each run, and every one goes through the same pipeline. An entry in the inventory is a function name, a source file, a ROM range and symbol addresses. It cannot carry a compiler flag or a special rule. The verifier rejects it if it tries.

It did not start that way. With the stock compiler, 320 of my first 660 functions came out as exactly the original instructions. I got the other 340 to match with post-compile passes chosen per function: 32 kinds of tested rewrite, each turning a pattern the compiler emits into the one the ROM contains. It worked, and it was the weak way to do it.

I wanted to know whether the gap was my tooling. The project builds with a native rebuild of the 1990s compiler, so I ran the original Windows binary over all 660 functions with every pass switched off. It built 519 of them, and for all 519 it produced the same bytes as the rebuild. The rebuild was faithful. The gap was real.

Someone had already explained it. [gmoben/lsdj-decompiled](https://github.com/gmoben/lsdj-decompiled), the 9.4.0 project this one started from, kept going after I branched off. Its [toolchain notes](https://github.com/gmoben/lsdj-decompiled/blob/master/docs/toolchain.md) show that Little Sound Dj was built with a modified GBDK: the same compiler, plus an optimisation that tracks what the registers hold and removes reloads, dead stores and jump trampolines that the stock compiler leaves in. No stock compiler can reproduce the ROM. That project models the author's compiler with one rule file, a fixed sequence of passes and a small compiler patch.

So I switched every one of my passes off and ran my C through their model instead. 592 of the 660 matched with nothing else changed. For the rest I used their C for the same routine, with its symbol addresses read again from the 9.4.2 ROM, and then added the functions they had and I did not. Then I deleted my 32 passes.

I spent an afternoon trying thirty C variants of one 149-byte function to move a single register spill before I read their notes. Read the notes first.

## Is that all the C there is?

I checked, because "687 functions" means little without knowing how many there were. A classifier goes through every labelled routine in the rebuilt disassembly and sorts it: compiled C, hand-written assembly, library code, or too short to tell. Compiled code from this compiler is easy to recognise. It saves `bc`, addresses its locals off the stack pointer, and returns through one exit.

The result: no compiled C outside the 687. 266 routines (16,295 bytes) are hand-written assembly, mostly interrupts and the core of the sound sequencer. 30 are GBDK library routines. 30 short ones were undecided, so I read them. 29 are text and tables that the disassembler decoded as instructions, and one is hand-written. A scan of the 51,019 bytes carved as data found nothing shaped like a compiled function.

This is a classifier and a hand-checked list, not a proof, and it only sees routines that have a label.

## What is not done?

- 587 of the functions (76,007 bytes) are this project's C. 100 (66,085 bytes) are upstream's C, three of them edited because 9.4.2 changed the code. That includes the instrument screen: my 1,652-line version only matched with the old passes, so the inventory uses theirs.
- Six functions carry an allocator hint in a source comment, inherited from upstream. The ROM allocates registers there in a way nothing in the C explains yet.
- 7,545 symbol names were inherited from a disassembly of 9.4.0. Their addresses are verified against 9.4.2. Their meanings are not all re-checked.
- The build is validated on arm64 macOS only.

## Who did what?

The symbol baseline comes from [gmoben/lsdj-decompiled](https://github.com/gmoben/lsdj-decompiled), an MIT-licensed decompilation of 9.4.0. So do the compiler model and 100 of the C functions. If you want the most complete picture of how Little Sound Dj is built, start there. The compiler is Michael Hope's GBDK 2.95 release, rebuilt natively with a small patch. Two memory bugs in that 2000-era compiler source made it crash about one run in twelve on large files until I fixed them. A third turned negative constants into zero on an arm64 host, so `s < -16` compiled as `s < 0`. One function I had written off as changed between versions was only that bug. The assembler and linker are RGBDS.

Most candidate C and much of the tooling was written by coding agents (Claude, Codex and Gemini) working against the byte-match gate. The gate is what made that workable: a function either reproduces the ROM or it is not accepted, so an agent's confidence does not count for anything.

## Try it

```sh
git clone https://github.com/company-company-company/lsdj-decomp
cd lsdj-decomp
cp /path/to/lsdj9_4_2.gb baserom.gb
bash tools/toolchain/build_native295.sh
make compare
```

If you want to help explain the six allocator hints, or turn more of the assembly into C, come and talk on [Discord](https://discord.companycompany.company).

[Read the release NFO](/lsdj-decomp/lsdj-decomp.nfo).
