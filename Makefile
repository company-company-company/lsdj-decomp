# Build system for the LSDj 9.4.2 disassembly.
#
# Mirrors the pret (https://github.com/pret) convention: hand-maintained RGBDS
# assembly that links into a byte-for-byte reproduction of the original ROM,
# verified with `make compare`.
#
# The ROM itself is not committed. Download it from littlesounddj.com (free
# for personal use) and drop it in the repo root as `lsdj9_4_2.gb`, or pass
# BASEROM=/path/to/it on the make command line (see README.md).

# --- RGBDS toolchain -------------------------------------------------------
# Override RGBDS to point at a local toolchain, e.g. `make RGBDS=rgbds-1.0.1/`.
RGBDS   ?=
RGBASM  ?= $(RGBDS)rgbasm
RGBLINK ?= $(RGBDS)rgblink
RGBFIX  ?= $(RGBDS)rgbfix
RGBGFX  ?= $(RGBDS)rgbgfx

RGBASMFLAGS  ?= -i include/ -i src/
RGBLINKFLAGS ?=
# Header is already baked into the ROM data; `-v` validates and recomputes the
# header + global checksums (a no-op while the build matches the original).
RGBFIXFLAGS  ?= -v

# --- Files -----------------------------------------------------------------
# BASEROM: your supplied original (input). TARGET: what we build (output).
# Either copy your ROM into the repo root as lsdj9_4_2.gb, or point BASEROM at
# it anywhere on disk:  make BASEROM=/path/to/your/lsdj9_4_2.gb compare
BASEROM  ?= baserom.gb
ROM_SHA1 := 200fe7ffb1b7933de32bb6b528d97457ee6a6558
# The generators (carve/main.asm) read the same path via this env var.
export LSDJ_BASEROM := $(BASEROM)

BUILD  := build
TARGET := $(BUILD)/lsdj9_4_2.gb
OBJ    := $(BUILD)/main.o
SYM    := $(BUILD)/lsdj9_4_2.sym
MAP    := $(BUILD)/lsdj9_4_2.map
MATCH_STAMP := $(BUILD)/matched/.stamp
NATIVE_MATCH_ROOT := $(if $(GBDK_295_NATIVE),$(GBDK_295_NATIVE),toolchain/gbdk-2.95-source/sdcc)
MATCH_INPUTS := tools/match/functions.json tools/match/verify_manifest.py \
	tools/match/match_function.py tools/match/store_literals.py tools/match/branch_patterns.py tools/match/hl_reloads.py tools/match/a_reloads.py $(wildcard tools/match/*.peep) \
	$(wildcard tools/match/candidates/*.c) tools/toolchain/native-295.patch \
	$(wildcard $(NATIVE_MATCH_ROOT)/bin/sdcc $(NATIVE_MATCH_ROOT)/bin/sdcpp $(NATIVE_MATCH_ROOT)/bin/as-gbz80)

.PHONY: all compare verify-rom verify-runtime sym carve listing audit clean tidy baseline progress match-smoke match-c match-string-length match-synth-wrap-index match-oam-wrappers version-audit
.SECONDARY:

all: $(TARGET)

# --- Carve: generate the disassembly from your ROM + the tracked symbol maps -
# src/bankNN.asm and src/main.asm are GENERATED (they are the ROM re-encoded as
# text, so they are never committed). A fresh clone builds them here from your
# ROM and the hand-curated symbols/bankNN.sym + carve metadata.
CARVED_ASM := $(wildcard symbols/bank*.sym)
carve: $(MATCH_STAMP) | $(BASEROM)
	tools/carve_clean.py

# Auto-carve on a fresh clone: main.asm is the linker entry point; if it is
# missing, generate the whole tree first.
src/main.asm: $(CARVED_ASM) tools/carve_clean.py tools/gen_main.py $(MATCH_STAMP) | $(BASEROM)
	tools/carve_clean.py

# --- Assemble + link + fix -------------------------------------------------
src/ramsections.asm: constants/ram.inc tools/gen_ram_sections.py tools/gen_sym.py
	tools/gen_ram_sections.py

$(OBJ): src/main.asm src/ramsections.asm include/hardware.inc $(BUILD)/rgbdscheck.o | $(BASEROM)
	@mkdir -p $(@D)
	$(RGBASM) $(RGBASMFLAGS) -o $@ $<

$(BUILD)/rgbdscheck.o: rgbdscheck.asm
	@mkdir -p $(@D)
	$(RGBASM) -o $@ $<

$(TARGET): $(OBJ)
	@mkdir -p $(@D)
	$(RGBLINK) $(RGBLINKFLAGS) -n $(SYM) -m $(MAP) -o $@ $<
	$(RGBFIX) $(RGBFIXFLAGS) $@

# --- Symbol file for emulator-assisted debugging ---------------------------
# rgblink's $(SYM) lists every named routine (BGB / SameBoy / Emulicious format)
# but NOT our RAM variables (EQU constants are not exported). `make sym` enriches
# $(SYM) in place with constants/ram.inc (idempotent), so build/lsdj9_4_2.sym is
# the single comprehensive symbol file -- correct next to the built ROM -- and
# then deploys a copy beside each other ROM you open. The copies are required:
# the debugger auto-loads a .sym only from beside the ROM, matching its basename,
# and the root + .emu ROMs aren't in build/. (A later relink resets $(SYM) to
# routines-only; re-run `make sym`.)
ROMSYM := $(BASEROM:.gb=.sym)
sym: $(TARGET)
	tools/gen_sym.py $(SYM) constants/ram.inc -o $(SYM)
	cp $(SYM) $(ROMSYM)
	@# Deploy a SECTIONS-ONLY map: Emulicious prefers <rom>.map over .sym as
	@# its single symbols source, but falls back to the .sym (which carries
	@# our curated comments) iff the map contributes zero symbols. Stripping
	@# the "$$addr = name" lines keeps the named sections AND the rich .sym.
	sed '/ = /d' $(MAP) > $(ROMSYM:.sym=.map)
	@if [ -e .emu/lsdj_song.gb ]; then cp $(SYM) .emu/lsdj_song.sym; \
	  echo "    deployed beside emulator ROM -> .emu/lsdj_song.sym"; fi
	@printf '==> %s (+ map with named RAM/SRAM sections) -> %s\n' "$(SYM)" "$(ROMSYM)"
	@echo "    Auto-loaded by Emulicious/BGB/SameBoy from beside the ROM."

# --- Verification ----------------------------------------------------------
# `compare` is the core invariant: the build must equal the original ROM,
# byte for byte. Keep this green through every disassembly change.
# Full annotated disassembly in one file -- the local stand-in for pasting the
# Emulicious debugger view (regenerate any time; git-ignored).
listing: src/main.asm
	tools/gen_listing.py -o $(BUILD)/listing.asm

# Cross-check a pasted Emulicious export against our symbols: prints only the
# actionable gaps (unsymboled code/data) vs cosmetic operand-quirks.
audit: sym
	tools/audit_export.py emulicious.out

compare: $(TARGET) | $(BASEROM)
	cmp $(BASEROM) $(TARGET)
	@test "`shasum -a 1 $(TARGET) | cut -d' ' -f1`" = "$(ROM_SHA1)"
	@echo "==> compare OK: build matches the original ROM byte-for-byte."

progress: carve
	python3 tools/coverage.py

verify-runtime: | $(BASEROM)
	tools/verify_runtime_provenance.py --rom $(BASEROM) $(if $(GBDK_295),--gbdk $(GBDK_295),)

# End-to-end check of the period SDCC -> asxxxx -> byte-extraction pipeline.
# The compiler payload is local/ignored; fetch it explicitly once.
match-smoke:
	tools/match/match_function.py --c tools/match/examples/add8.c --func add8 \
		--expect "c5 f8 08 2a 86 4f 59 c1 c9"
	tools/match/match_function.py --c tools/match/examples/external_call.c \
		--func call_helper --symbol helper=0x1234 \
		--expect "c5 f8 04 7e f5 33 cd 34 12 4b e8 01 59 c1 c9"
	tools/match/match_function.py --driver lcc \
		--c tools/match/examples/local_data.c --func read_data --address 0x1234 \
		--expect "c5 f8 04 4e 3e 46 81 5f 3e 12 ce 00 57 1a 4f 59 c1 c9"

# Authoritative scalable gate for every accepted exact-C translation. The
# generated includes are bytes emitted by the verified compiler output; the
# maintainable source of truth remains the tracked C in the manifest.
$(MATCH_STAMP): $(MATCH_INPUTS) | $(BASEROM)
	@mkdir -p $(dir $@)
	tools/match/verify_manifest.py --rom $(BASEROM) --output-dir $(dir $@)
	@touch $@

match-c: $(MATCH_STAMP)

# First exact match against a real LSDj 9.4.2 function. The matcher applies
# ASxxxx same-area relocations at the function's actual ROM address.
match-string-length: | $(BASEROM)
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/string_length.c \
		--func StringLength --offset 0x36cf --rom $(BASEROM)

# Second exact real match. A target-specific peephole removes a redundant
# register round trip emitted immediately before the constant mask.
match-synth-wrap-index: | $(BASEROM)
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/synth_wrap_index_32.c \
		--func SynthWrapIndex32 --offset 0x758da --rom $(BASEROM) \
		--peep-file tools/match/lsdj.peep

# OAM field helpers generated from closely related source shapes.
match-oam-wrappers: | $(BASEROM)
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/oam_wrappers.c \
		--func PositionWavSprites --offset 0x3173 --rom $(BASEROM) \
		--symbol SetOAMByte=0x3151 --peep-file tools/match/lsdj.peep
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/oam_wrappers.c \
		--func SetSpriteX --offset 0x31b2 --rom $(BASEROM) \
		--symbol SetOAMByte=0x3151 --peep-file tools/match/lsdj.peep
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/oam_wrappers.c \
		--func SetSpriteY --offset 0x31e0 --rom $(BASEROM) \
		--symbol SetOAMByte=0x3151 --peep-file tools/match/lsdj.peep
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/oam_wrappers.c \
		--func ClearSpriteY --offset 0x319b --rom $(BASEROM) \
		--symbol SetOAMByte=0x3151 --peep-file tools/match/lsdj.peep
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/oam_wrappers.c \
		--func SetSpriteTile3 --offset 0x3219 --rom $(BASEROM) \
		--symbol SetOAMByte=0x3151 --peep-file tools/match/lsdj.peep
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/oam_wrappers.c \
		--func SetSpriteTile4 --offset 0x3230 --rom $(BASEROM) \
		--symbol SetOAMByte=0x3151 --peep-file tools/match/lsdj.peep
	tools/match/match_function.py --driver lcc \
		--c tools/match/candidates/oam_wrappers.c \
		--func SetSpriteAttr --offset 0x3247 --rom $(BASEROM) \
		--symbol SetOAMByte=0x3151 --peep-file tools/match/lsdj.peep

# Audit inherited 9.4.0 labels against the private 9.4.0 and 9.4.2 ROMs.
# Pass LSDJ940_ROM and LSDJ940_SYMBOLS explicitly; neither input is vendored.
version-audit:
	@test -n "$(LSDJ940_ROM)" || { echo "error: set LSDJ940_ROM=/path/to/lsdj9_4_0.gb"; exit 1; }
	@test -n "$(LSDJ940_SYMBOLS)" || { echo "error: set LSDJ940_SYMBOLS=/path/to/lsdj-decompiled/src"; exit 1; }
	tools/audit_version_symbols.py --old-rom "$(LSDJ940_ROM)" --old-symbols "$(LSDJ940_SYMBOLS)"

# Confirm a supplied base ROM is the exact expected revision.
verify-rom: | $(BASEROM)
	@test "`shasum -a 1 $(BASEROM) | cut -d' ' -f1`" = "$(ROM_SHA1)"

# Regenerate the bootstrap baseline from the base ROM (one-time; clobbers
# hand edits to src/main.asm -- see tools/gen_baseline.py).
baseline: | $(BASEROM)
	tools/gen_baseline.py $(BASEROM) -o src/main.asm

# --- Housekeeping ----------------------------------------------------------
# `clean` also removes the deployed root symbol copy (.emu/ is gitignored runtime).
clean:
	rm -rf $(BUILD) $(ROMSYM)

tidy:
	rm -f $(OBJ) $(BUILD)/rgbdscheck.o $(SYM) $(MAP) $(ROMSYM)

# Helpful message if the user has not supplied the ROM yet.
$(BASEROM):
	@echo "error: base ROM not found: $(BASEROM)"; \
	echo "Download LSDj 9.4.2 from https://www.littlesounddj.com/ (free for"; \
	echo "personal use) and place it here as '$(BASEROM)', or pass"; \
	echo "BASEROM=/path/to/your/rom.gb. Expected sha1: $(ROM_SHA1)"; \
	exit 1
