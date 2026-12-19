# Little Sound Dj 9.4.2 song format and playback

This specification targets song revision **22** (`$16`) on a 128 KiB cartridge. It describes observable formats, arithmetic and state transitions. It contains no executable excerpts, sample assets or ROM tables. A writer can use the literal and run forms below without any ROM dependency.

The file layout and internal-clock playback model have different verification limits. The layout follows the 9.4.2 readers and writers. Playback includes derived formulas checked against the local tables. The final section identifies behavior that still needs device traces before claiming identical audio. Names in the evidence notes identify routines in this project and can be misleading in isolation.

## 1. Conventions

All addresses prefixed by `$` are hexadecimal. Intervals include both endpoints. All indexes start at zero unless explicitly stated. A byte is unsigned except where signed two's complement is specified. Truncate byte arithmetic modulo 256 and word arithmetic modulo 65536. Store words low byte first. In packed fields, bit 0 is least significant and `xy` means two hex digits, high nibble first.

For any flat save offset `p`, select RAM bank `floor(p / 8192)` and address `$A000 + (p mod 8192)`. A CPU address without its RAM bank is ambiguous. Song offsets are relative to the **decompressed** song, even when discussing a stored project.

## 2. Cartridge and exported files

### 2.1 Directory

A raw `.sav` is exactly 131072 bytes. No prefix, checksums or inter-bank padding are required.

| Flat offsets | Bytes | Contents |
|---|---:|---|
| `$00000–$07FFF` | 32768 | Live working song, banks 0–3. Can contain unsaved changes. |
| `$08000–$080FF` | 256 | 32 names, eight bytes each, slot `s` at `$8000 + 8s` |
| `$08100–$0811F` | 32 | One save revision counter per slot |
| `$08120–$0813D` | 30 | Reserved, preserve on edit |
| `$0813E–$0813F` | 2 | Lowercase ASCII `jk`, in that order |
| `$08140` | 1 | Working slot 0–31, or `$FF` for none |
| `$08141–$081FF` | 191 | Block owners, one byte per physical block |
| `$08200–$1FFFF` | 97792 | 191 blocks of 512 bytes, banks 4–15 |

**Block IDs are one-based.** Block `b` has owner at `$8140 + b` and begins at `$8000 + 512b`. In cartridge terms its bank is `4 + floor(b / 16)` and its address is `$A000 + 512(b mod 16)`. Block zero is the directory. Block 16 starts bank 5. Block 191 ends at the last byte of the save. The smaller-memory compatibility path limits allocation to IDs 1–63.

An owner 0–31 associates a block with that slot. The allocator considers larger values free. Write `$FF` for free space. To open a slot, scan **in increasing block order** for the first matching owner, then follow the in-stream links. There is no per-slot head pointer. Freeing a slot releases all its blocks. To replace a song, build the new image separately, ensure it fits, then install names, counters, owners and links together. Leave unrelated projects and the working song intact unless intentionally updating them.

Use uppercase letters and digits for portable names, with zero padding to eight bytes. Preserve all eight bytes when importing. The save counter is independent of the song format. The device's save path uses the previous active slot's counter plus one, wrapping at 256. With no active slot it starts at zero. A new directory has zeroed names, the marker, and `$FF` for the active slot and all owners.

### 2.2 Single-project exchange

A portable `.lsdsng` contains exactly eight name bytes, the one-byte save counter at offset 8, then the compressed stream beginning at offset 9. Omit the directory. Write complete 512-byte blocks in traversal order, giving a length of `9 + 512N`. In this representation block 1 starts at 9, block 2 at 521. Use consecutive continuation IDs starting with 2. A sequential reader skips to the next block boundary on a link, ignoring the original physical ID. Rebuild links when placing the project in a fragmented save. Never relocate a link by searching raw bytes for a marker that could be a token operand.

This exchange convention follows the [repository's format notes](../vendor/lsdj940-docs/save_format.md) and the [liblsdj project reader](https://github.com/stijnfrishert/liblsdj/blob/master/liblsdj/src/project.c). The cartridge routines operate on SRAM blocks.

### 2.3 Stream grammar

Read one token at a time. Operands are raw bytes, including counts equal to control values. The output position continues across block switches.

| Input token | Decoder action |
|---|---|
| Any byte except `$C0` and `$E0` | Append that byte |
| `$C0 $C0` | Append one literal `$C0` |
| `$C0 v n`, `v ≠ $C0` | Append `n` copies of `v` |
| `$E0 $E0` | Append one literal `$E0` |
| `$E0 $F0 n` | Append the 16-byte default wave pattern `n` times |
| `$E0 $F1 n` | Append the 16-byte legacy instrument pattern `n` times |
| `$E0 b`, `1 ≤ b ≤ 191` | Discard the rest of this block and continue at the first byte of block `b` |
| `$E0 $FF` | End of project, ignore remaining block padding |

Each count is the number of repetitions. Zero emits nothing. Generate counts 1–255. Split longer runs. A literal `$C0` can only be escaped, since it collides with the run introducer. A run of `$E0` is representable with the run token, though the native encoder escapes each occurrence.

The two dictionary entries are fixed format constants, independent of the project's editable instruments and waves. The following rules reconstruct them without a ROM image.

* **Wave.** Generate 32 unsigned sample levels. Start with a rising staircase from level 2 through 13 inclusive. Use one sample at levels 2 and 13, two at 6, 8 and 11, and three at every other level. Prefix levels 7 and 1, and append level 14. Exchange positions 2 and 3, then exchange 29 and 30. Pack adjacent levels high first. This describes the 9.4.2 decoder's native orientation. The [liblsdj desktop dictionary](https://github.com/stijnfrishert/liblsdj/blob/master/liblsdj/src/defaults.h) uses a different wave pattern. Prefer ordinary literals or runs for portable output.
* **Legacy instrument.** Begin with sixteen zero fields. Set offsets 0, 3, 6, 9 and 13 to decimal 168, 255, 3, 208 and 243 respectively. This expansion has no dependence on instrument type or alignment. Do not substitute a newly allocated 9.4.2 instrument.

A simple compatible writer escapes the two reserved literals, encodes other identical runs of four or more bytes with RLE and copies the remainder literally. The native encoder also recognizes consecutive full default wave patterns and uses the wave token. It does not need the legacy instrument token. Keep each token inside one block. The native encoder checks after each token and links when 508 or more bytes are occupied. A token can therefore end at byte index 509, leaving two bytes for the link. A simpler writer may link earlier. Reserve two bytes for the terminator even in the last block, and zero unused tails. Permit a final block containing only the terminator.

Check every read against the current block boundary, every expansion against the 32768-byte output limit, and each jump against the file's block count, owner and visited set. Reject cycles, cross-slot links, missing terminators and short or overlong songs. Report owned but unreachable blocks separately. A valid full song can expand to more than 32 KiB of **encoded** data because of escaping.

**Checks.** A run of 256 zeros needs two counts, 255 and 1. A 32768-zero codec fixture needs 128 runs of 255 plus one run of 128. The stream including its terminator occupies 389 bytes and fits one block. This fixture tests compression only. A fragmented chain 1 → 16 → 191 reads at `$8200`, `$A000`, `$1FE00` and must include the same owner at `$8141`, `$8150`, `$81FF`.

Evidence includes `FormatFileSpace`, `FileScanSlotNames`, `FindFreeBlock`, `ClearFileName`, `CompressSong`, `FileReadCompressedBlock`, `DecompressBlock`, and the bank `$1C` run and dictionary emitters. The label `DecompressSpecial` at `$46E1` is inside the compressor's epilogue. The actual special-token dispatcher starts at `$46E3`.

## 3. Working song

### 3.1 Complete address space

Each SRAM bank holds 8192 bytes. Preserve fields marked opaque when editing. No interpretation of the opaque space is required for the example below.

| Song range | Size or shape | Meaning |
|---|---:|---|
| **Bank 0** | | |
| `$0000–$0FEF` | 255 × 16 | Phrase note bytes |
| `$0FF0–$0FFF` | 16 | Song bookmark rows, unused `$FF` |
| `$1000–$108F` | 144 | Opaque |
| `$1090–$128F` | 32 × 16 | Groove durations in ticks |
| `$1290–$158F` | 192 × 4 | Song rows, PU1, PU2, WAV, NOI |
| `$1590–$168F` | 256 | Remainder of historical sequence area, outside legal 9.4.2 rows |
| `$1690–$188F` | 32 × 16 | Table envelopes |
| `$1890–$1A4F` | 14 × 32 | Speech words addressable from the editor |
| `$1A50–$1DCF` | 896 | Further space in the 42-word storage region |
| `$1DD0–$1DF9` | 14 × 3 | Editable speech names |
| `$1DFA–$1E77` | 126 | Remaining historical word-name space |
| `$1E78–$1E79` | 2 | ASCII `rb` |
| `$1E7A–$1FB9` | 64 × 5 | Instrument names |
| `$1FBA–$1FFF` | 70 | Opaque |
| **Bank 1** | | |
| `$2000–$201F` | 32 | Opaque |
| `$2020–$203F` | 32 | Table allocation, one byte each |
| `$2040–$207F` | 64 | Instrument allocation, one byte each |
| `$2080–$287F` | 128 × 16 | Chain phrase numbers |
| `$2880–$307F` | 128 × 16 | Chain transposes |
| `$3080–$347F` | 64 × 16 | Instrument records |
| `$3480–$367F` | 32 × 16 | Table transposes |
| `$3680–$387F` | 32 × 16 | Table command 1 |
| `$3880–$3A7F` | 32 × 16 | Table value 1 |
| `$3A80–$3C7F` | 32 × 16 | Table command 2 |
| `$3C80–$3E7F` | 32 × 16 | Table value 2 |
| `$3E80–$3E81` | 2 | ASCII `rb` |
| `$3E82–$3EA1` | 32 | Phrase allocation bitmap, last bit unused |
| `$3EA2–$3EB1` | 16 | Chain allocation bitmap |
| `$3EB2–$3FB1` | 16 × 16 | Synth settings |
| `$3FB2–$3FFF` | 78 | Properties and application state |
| **Bank 2** | | |
| `$4000–$4FEF` | 255 × 16 | Phrase command IDs |
| `$4FF0–$5FDF` | 255 × 16 | Phrase command operands |
| `$5FE0–$5FFF` | 32 | Opaque |
| **Bank 3** | | |
| `$6000–$6FFF` | 256 × 16 | Packed 4-bit wave frames |
| `$7000–$7FEF` | 255 × 16 | Phrase instrument numbers |
| `$7FF0–$7FF1` | 2 | ASCII `rb` |
| `$7FF2–$7FFE` | 13 | Opaque |
| `$7FFF` | 1 | Song revision `$16` |

Write all three markers. The device's initialization check accepts any one. `FileUpgradeSong` migrates older revisions in order. Changing the revision byte alone is insufficient. The bounds here follow `ReadSeqByte`, `WriteBookmarkByte`, `WordScreenInput`, `DrawSpeechInstrScreen` and `FileUpgradeV19` where the older [constant map](../constants/song.inc) gives larger capacities or strides.

### 3.2 References, rows and empty values

* Index a song cell at `$1290 + 4r + c`, with `0 ≤ r < 192` and `0 ≤ c < 4`. Each nonempty byte selects chain 0–127. Write `$FF` for empty. The reader normalizes high-bit-set values to empty. Keep bookmarks sorted and fill remaining slots with `$FF`.
* A chain, phrase, table or groove row uses `16 × object + step` relative to each appropriate plane. A chain step references phrase 0–254. `$FF` ends the chain. A transpose is a signed semitone delta, zero for unchanged pitch.
* Phrase note zero means no new note. Pulse notes 1–108 are chromatic with 1 displayed as C-2. WAV labels the corresponding oscillator one octave lower. Noise, kit and speech use the encodings below. Instrument `$FF` retains the current instrument. Values 0–63 select records. `$40` is the WAV speech pseudo-instrument and has no regular record. Command zero means no command. A command may occur on a row without a new note.
* Set byte allocations to 1 for used objects and 0 for free. For chain or phrase `i`, set bit `i mod 8` in byte `floor(i / 8)` relative to its bitmap. Include reused objects and references from commands. Preserve intentionally allocated but currently unreferenced objects on round trips.
* Table planes are independent. Clearing a table zeros all six planes. Table zero and instrument zero are valid. Do not use zero as an empty chain or phrase reference.

### 3.3 Properties

| Offset | Interpretation |
|---|---|
| `$3FB2–$3FB3` | Working hours and minutes |
| `$3FB4` | Numeric tempo. Byte values 40–255 mean that BPM, 0–39 mean 256–295 BPM. |
| `$3FB5` | Signed song transpose |
| `$3FB6–$3FB8` | Clock fields, hours, minutes, seconds |
| `$3FB9` | Preserved with clock state |
| `$3FBA–$3FBB` | Key delay and repeat, low nibbles |
| `$3FBC–$3FC0` | Font, sync mode, color set, secondary sync setting, clone mode |
| `$3FC1` | Work marker, ASCII space after save and `!` when changed |
| `$3FC4–$3FC5` | Synth flags, synths 8–15 in the first byte and 0–7 in the second, low bit first |
| `$3FC6–$3FC9` | Editor instrument selection per channel |
| `$3FCA–$3FCB` | Saved work-hour and minute snapshot |
| `$3FCC` | Tempo mode, 0 numeric or 1–3 fixed timing |

Preserve unlisted property bytes. Use sync mode zero for stand-alone internal timing. `SaveTempoProps`, `SaveSyncMode`, `ProcessInput`, `SynthCalcParamAddr` and bank `$01` initialization establish these fields.

### 3.4 Instrument records

Record `i` begins at `$3080 + 16i`. Offsets in this table are **decimal**. Preserve unused fields. On first allocation the editor copies only a type-specific prefix. Choose an instrument appropriate to the destination channel because voice setup dispatches by channel.

| Offset | Pulse (type 0) | Wave (type 1) | Kit (type 2) | Noise (type 3) |
|---:|---|---|---|---|
| 0 | Type | Type | Type | Type |
| 1 | Envelope node 1 | Level | Level | Envelope node 1 |
| 2 | PU2 transpose | Loop span control | Kit A and flags | 0 free, nonzero safe |
| 3 | Length | Starting frame | Length A | Length |
| 4 | Sweep | Preserve | Preserve | Default noise note |
| 5 | Pitch and table flags | Pitch and table flags | Pitch, table and loop flags | Pitch and table flags |
| 6 | Table | Table | Table | Table |
| 7 | Duty and output | Output | Output | Output |
| 8 | Command rate | Command rate | Signed pitch adjustment | Command rate |
| 9 | Envelope node 2 | Play mode | Kit B and flags | Envelope node 2 |
| 10 | Envelope node 3 | Frame span control | Mixing mode | Envelope node 3 |
| 11 | Fine pitch | Frame speed control | Length B | Preserve |
| 12 | Preserve | Signed fine pitch | Offset A | Preserve |
| 13 | Preserve | Preserve | Offset B | Preserve |
| 14–15 | Preserve | Preserve | Preserve | Preserve |

* Set the type byte to the indicated integer. Offset 6 bit 5 enables the instrument table. Bits 0–4 select 0–31, including bit 4. Offset 7 bits 0 and 1 route left and right respectively. Both set gives stereo. Pulse duty is offset 7 bits 7–6, selecting 12.5%, 25%, 50% or 75%.
* Offset 5 bit 0 selects vibrato phase and bits 2–1 select waveform. Bit 3 selects per-instrument table stepping. For tonal voices, speed selection in priority order is bit 7 STEP, bit 4 TICK, bit 6 DRUM for non-kit voices, otherwise FAST. Bit 5 suppresses normal transpose on pulse, wave and noise. Kit repurposes bits 6 and 5 for looping A and B respectively. The kit setup at bank `$02:$5D3F–$5D45` resolves an older conflicting bit assignment.
* Pulse/noise length bit 6 enables the length counter. Low six bits preload it. For a displayed length `d` from 0 to 63, store `$7F − d`. Zero disables it. PU1 complements the stored sweep on transfer to the APU. Store `$7F` for no effective sweep. PU2 adds its separate transpose before period lookup.
* Each envelope node packs a 4-bit level above a 4-bit rate. Start at node 1's level. Node 1's rate moves to node 2's level, node 2's rate to node 3's level, and node 3's rate to silence. A zero rate holds. For each nonzero rate step one level toward the target on counter expiry, then reload or advance the stage. Rates 1–4 take the indicated number of timer services per level. Rates 5–9 take 6, 8, 11, 15 and 20 services respectively. Rates 10–15 take 27, 36, 48, 64, 86 and 115. Count timer services for these intervals.
* Wave and kit level is bits 6–5 of offset 1. Codes 0, 1, 2 and 3 produce mute, full, half and quarter amplitude. Wave mode 0 is manual, 1 once, 2 loop, 3 ping-pong and 4 resync.
* Kit selectors use bits 0–5. Bit 7 retains the original attack before the selected loop start. Selector A bit 6 selects half speed. Length zero leaves the original end in force. Offsets and nonzero lengths count 16-byte chunks. Mixing modes `$D0–$D3` select hard clip, soft clip, fold and wrap in that order.

Evidence includes `ClaimInstrSlot`, `DrawPulseInstr`, `DrawWaveInstr`, `DrawNoiseInstr`, `DrawKitInstr`, `DrawSpeedModeName`, bank `$02` voice setup and bank `$00` envelope service. The table selector is masked by 31 in voice setup.

### 3.5 Synths and stored wave frames

Synth `s` has a 16-byte parameter record at `$3EB2 + 16s` and 16 frames starting at `$6000 + 256s`. The synthesizer renders into SRAM. A player should read the **stored frames** directly, including hand edits. Regenerating frames from the settings can destroy those edits.

| Decimal offset | Parameter consumed by the renderer |
|---:|---|
| 0 | Source signal 0–2 or 3 for frame input |
| 1 | Filter response 0 low-pass, 1 high-pass, 2 band-pass, 3 all-pass, 4 notch |
| 2 | Wave-shape curve start in high nibble, end in low nibble |
| 3 | Distortion 0 clip, 1 fold, 2 wrap |
| 4 | Additional filter processing selector |
| 5, 9 | Start and end amplitude multipliers |
| 6, 10 | Start and end wave segment controls |
| 7, 11 | Start and end cutoff controls, each shifted left three bits as a byte |
| 8, 12 | Start and end additive sample offsets |
| 13, 14 | Start and end distortion window controls, each increased by 15 as a byte |
| 15 | Preserve |

For each endpoint pair `a,b`, set `d = min(255, abs(a−b)+1)`. At frame `i`, use `j=i` for ascending curves or `j=15−i` for descending curves. The interpolated value is `min(a,b) + floor(jd/16)`. Endpoint rounding matters. Frame-input mode reads frame `240+s`. The editor composes samples, applies filtering and packs the destination.

Absolute frame `f` contains 32 samples in 16 bytes. Sample `k` uses `$6000 + 16f + floor(k/2)`, high nibble for even `k`. Those nibbles are the raw wave RAM values. For a graphical wave-editor point `x`, the editor stores the inverted 4-bit level at `(x+1) mod 32`. Do not rotate or invert the stored frame again for direct playback.

For an automated wave instrument, let `n = 15 − (record[10] & 15)` and `m = min(n, 15 − (record[2] & 15))`. Start at the complete frame number in field 3. For `n > 0`, the forward relative positions are 0 followed by `floor((16i−1)/n)` for `i=1…n`. This formula reproduces all 120 forward increments for spans 1–15. Once stops at the terminator. Loop adds a jump back by the sum of the last `m` increments. Ping-pong and resync append the negatives of those increments in reverse order. Resume at forward increment `n−m` (zero-based) on reaching the terminator. A zero delta terminates a pass. Resync requests an immediate wave RAM reload. Use byte arithmetic for frame position. The initial timer is field 11 plus 4, subsequent reloads field 11 plus 3. A nonzero timer decrements without advancing and a zero timer processes the next delta.

Evidence includes `SynthDataAddr`, `SynthFillWaveRange`, `SynthReadWaveSram`, `SynthComposeWave`, `SynthWriteWaveCol`, `AccessWaveFrame`, `SndSetKitParams` and `SndWaveRetrigDispatch`. The latter two use the triangularly indexed data at bank `$02:$7EC6` for wave motion despite the legacy kit label.

### 3.6 Speech and kit resources

An editable speech word `w` has 16 pairs at `$1890 + 32w`. Pair `k` stores the allophone at `2k` and duration at `2k+1`. Its name starts at `$1DD0 + 3w`. Use WAV instrument `$40` and note `w+1`. A nonzero allophone `a` selects sample `(a−1) mod 15` in bank `$19 + floor((a−1)/15)`, adding five if this reaches `$1B` or higher. Zero silences the voice. A positive duration advances to the following pair and counts down, including the current tick. A zero duration becomes the stopped timer `$FF`. Terminate explicitly inside the word.

For a kit note `xy`, high nibble `x` triggers A and low nibble `y` triggers B. Zero omits that trigger. Values 1–15 select sample indexes 0–14. A kit index `k` selects ROM bank `8+k`, adding five when the result reaches `$1B`. Validate that the chosen bank exists and contains a kit. Each sample's start and exclusive end are consecutive little-endian pointers in a 16-entry boundary table at the start of the kit bank. Loop flags are packed low-bit-first at bank offsets `$5C–$5D`. Respect the kit's forced loop flags. Apply the instrument offsets to the start, cap any explicit end at the sample boundary and reject out-of-range pointers. Process data in 16-byte wave RAM transfers. The initial kit frequency control is `$0749` at normal speed or `$0692` at half speed, plus the signed adjustment.

Neither song container embeds kit audio or speech recordings. A receiver needs a compatible, independently supplied kit set, including matching slot assignments. The same file can sound different with different kits.

## 4. Playback model

### 4.1 Clocks

Separate timer service from musical ticks. In normal DMG operation VBlank adds six units of timer work and reloads TIMA to `$B7`. TMA is `$49`, TAC is `$06`. An empty work counter makes the timer handler return. Otherwise it consumes one unit. The double-speed path budgets twelve units, reloads TIMA to `$6E` and skips alternate units. Envelope and fast modulation work can run several times between musical ticks.

With internal clock enabled, subtract 2048 from a 16-bit phase accumulator per serviced update. If this borrows, add the reload, retaining the fractional remainder, and send a clock event. For numeric tempo `B`, the DMG reload is `round(1834829/B)`. The alternate table is `round(1879077/B)`. These are fitted integer formulas with half-up rounding, checked for all 256 indices of each table. Fixed modes 1–3 instead reload `2048 × (4−mode)`. At 120 BPM the DMG reload is 15290. While playing, a clock event calls the bank 2 tempo gate. A nonzero skip count decrements and returns. Otherwise run one tick and drain the additional repeat count, decrementing it per extra tick.

For a musical timeline, 24 ticks per beat gives nominal tick length `60/(24B)` seconds. The hardware accumulator accounts for quantization. Do not run a whole musical tick on every VBlank. For register timing preserve the timer phase, restart state and independent channel countdowns.

### 4.2 Playback pipeline

1. **Consume queued rows** on active channels in order WAV, PU1, PU2, NOI. A queued trigger is cleared as it is consumed. Apply note and phrase effects, then decrement the note countdown. Rows without a new pitch can still change effects.
2. **Service delayed effects** in slot order 0–11. Slots 0–3 are phrase effects, 4–7 table column 1 and 8–11 column 2. Within a group, channel order is PU1, PU2, WAV, NOI. A due kill takes precedence over a retrigger in the same slot.
3. **Run table and modulation work** in order WAV, PU1, PU2, NOI. Process speech if its counter is live, then automated WAV playback if active.
4. **Prepare the next rows** in order PU1, PU2, WAV, NOI. Handle delay countdowns first. Advance a channel when its note countdown reaches zero. Resolve phrase and chain boundaries, read the command and apply immediate control flow before loading note and instrument state. Queue the trigger for consumption on the next pass.

On restart the engine prepares state before normal consumption. Start with phrase and groove cursors one step before zero. When starting from an empty song cell, scan backward in that channel to a preceding chain. Deactivate if none exists. After 16 phrase rows advance the chain step. A missing phrase or step 16 ends that chain. In song mode advance the channel's song row. An empty row after a run of chains loops to the beginning of that contiguous run. Channels can loop independently.

Groove `g` starts at `$1090 + 16g`. Advance the cursor, wrapping after step 15. A zero entry returns to entry zero immediately. Always give entry zero a positive count. A repeating 6 gives four rows per beat. Alternating 7 and 5 preserves the mean and delays every second row by one tick. `G` takes the low five operand bits and resets the groove cursor before reloading. A delayed note deducts the accumulated delay from the next duration up to `duration−1`, carrying any excess forward.

Evidence includes `TimerHandler`, `VBlankHandler`, `SendByteStep`, `GetTempoTimerValue7`, `SndRunFrame`, `SndTick`, `SndStartChanFromRow`, `SndUpdateChannel` and `SndAdvanceGrooveCursor`.

### 4.3 Tables

An instrument table starts with fresh cursors. In ordinary mode the first row is zero and the command cursors wrap modulo 16. In step mode the cursors belong to the instrument and can continue across triggers. The first command shares its row with transpose. The second command has a separate row. Retain separate envelope, table timing and command-rate counters.

* Process the envelope independently before the command columns. A low nibble of zero ends the envelope stream. Values 1–14 apply the high-nibble level for that many ticks. A low nibble of 15 jumps to the row in the high nibble, with one redirect allowed on this pass. Normal rows advance modulo 16.
* When due, resolve column 1, then column 2. Resolve each column's hop before dispatch. A table hop changes only its own cursor group. Its high nibble supplies a repeat count when nonzero. Initialize the row counter on first use, decrement on each taken hop, then reset and continue when exhausted. Avoid recursive self-hops. Both columns can select chord or groove state.
* Apply transpose from the first cursor unless column 1 is a slide. For noise, apply the difference from the previous table transpose. For kits, add the signed delta to the wave frequency. Advance table timing, dispatch command 1 then command 2, then decrement the table countdown. An initial table groove selector of 32 selects every tick. A groove command can change it to an ordinary groove.
* The separate chord/modulation countdown reloads from instrument command rate and decrements on intervening ticks. Thus rate zero updates every tick and rate `r` gives an interval of `r+1`.

Evidence includes `ReadTableStep`, `SndReadCmdStream`, `SndStepTablePtrs`, `SndDecodeNibbles`, `SndApplyTableCmd` and `SndRunTableStep`.

### 4.4 Command IDs and effects

The stored command byte is a numeric ID. In this table IDs are decimal, `v` is the operand and `x,y` are its high and low nibbles. Interpret offsets modulo their destination widths.

| ID | Letter | Operation |
|---:|:---:|---|
| 0 | — | No new command |
| 1 | A | Start table `v` if below 32, resetting both cursors and envelope. Otherwise stop the table. |
| 2 | B | Chance. In a phrase, compare each nibble with a separate random byte modulo 15. A nibble less than or equal to the draw suppresses its half of the kit note. If both fail, advance the groove without a trigger. |
| 3 | C | Chord. Cycle root, root plus `x`, then root plus `y` when `y` is nonzero. Zero clears the chord. |
| 4 | D | Delay by `v` ticks, using the remaining-duration rule above. Zero has no delay. |
| 5 | E | Pulse/noise level `x` and envelope control `y`. Bit 3 of `y` selects target 15 or 0. Low three bits select the step interval of `round(5.59 × (y mod 8))` timer services, with zero holding the level. WAV uses the low two bits for level, from 0 mute to 3 full. |
| 6 | F | On pulse set fine pitch to `8y` units. PU2 also sets transpose to `x`. WAV uses a separate handler. |
| 7 | G | Select groove `v mod 32` and restart its cursor. |
| 8 | H | Hop. See below. |
| 9 | K | Kill now for zero. Otherwise arm the current slot's kill timer. |
| 10 | L | Slide toward a target pitch instead of an immediate pitch replacement. Ignored on noise. |
| 11 | M | Adjust master output, left with `x` and right with `y`. |
| 12 | O | Route the channel using bits 0–1, with the instrument's left/right convention. |
| 13 | P | Pitch change, using the mode-dependent rule below. |
| 14 | R | Retrigger, using independent slot and timer paths below. |
| 15 | S | Modify sweep and retrigger PU1. No operation on PU2. Adjust kit windows on WAV or add a noise index delta. |
| 16 | T | Replace the tempo byte, clear fixed tempo mode and recompute the reload. |
| 17 | V | Vibrato rate `x`, depth `y`. |
| 18 | W | Set pulse duty from low two bits. For WAV, a nonzero `x` sets the timer and reload to `x−1`. A nonzero `y` sets the forward span and rebuilds the motion. |
| 19 | Z | Recall the last stored command for this source with randomized operand adjustments. |

**Random source.** On restart the tick handler seeds a 16-bit state from the hardware divider. For each draw, replace the state with `(17 × state + 23699) mod 65536` and take the high byte. Table B compares `16x` with a fresh byte and redirects its column to row `y` if the former is larger. Z restores the remembered command and adds random offsets to its saved operand. For each nonzero nibble limit `l`, draw a byte modulo `l+1`. Zero limits consume no draw. Weight the high offset by 16 and add both offsets with byte wrap.

**Phrase hop.** `HFF` stops playback. With high nibble zero, jump to row `y` of the next phrase in chain/song mode or of the current phrase in phrase mode. With a nonzero high nibble, jump within the current phrase. On the first visit set the counter to `x` and take the jump. On subsequent visits decrement first, falling through when the counter becomes zero. Permit one redirect per preparation pass, then fetch the destination command. Keep phrase hop state separate from the two table hop counters.

**Kill and retrigger.** Kill uses slot flag bit 0 and stores `v` for phrase slots or `v−1` for table slots. At slot service, kill if already zero, otherwise decrement. Killing clears the channel's three effect slots, table, pitch rate, displayed note and chord. For ordinary retrigger, set slot bit 1 and compute `t = (y−1) mod 16`. Multiply by `commandRate+1` unless `t=15`. Keep the high nibble as a signed volume adjustment in units of one level. A phrase retrigger clears its initial delay, a table retrigger fires directly. At expiration reapply volume, restart an enabled instrument table for a phrase retrigger, trigger the voice and reload the interval. A resulting interval of 15 clears the slot after firing. `R8y` selects a distinct timer-service path. Set its initial timer to `1+y(commandRate+1)` and its repeat rate to the low nibble of that result. Rate zero disables repetition.

**Pitch.** Ignore zero notes for transposition. Unless disabled, add the chain transpose in chain/song mode and the signed song transpose on melodic channels. Noise omits the song transpose. Wrap melodic results into 1–108 by octaves. Kits bypass melodic transposition. The ordinary DMG period for zero-based semitone `i` is `2048 − round(2003.96 × 2^(−i/12))`. This fit matches all 108 entries used by `UiLoadHwTables` on its ordinary path. Apply PU2 transpose before lookup. Interpolate fractional notes between adjacent periods using the rounded product of the period difference and the fraction divided by 256. The pitch accumulator is centered at `$8000`, with 256 units per semitone. Subtract pulse fine pitch and add signed wave fine pitch. Add chord, table and vibrato offsets before converting to a period.

For ordinary `P`, interpret `v` as signed `p`. Divide `abs(p)` by 4 to obtain quotient `q` and remainder `r`. The signed rate is `sign(p) × (q+1) × (2q+r)`. This matches all 256 entries. Clear the previous target. In TICK mode multiply the tonal rate by four. FAST advances in the timer service. STEP applies a one-time `8p` increment to tonal pitch. Kit frequency uses signed `p` directly as the ordinary rate or `3p` as an immediate increment in STEP mode. Noise stores a separate delta. For a slide with a nonzero target, clamp when the accumulated pitch reaches or crosses that target in the direction of travel, then clear the rate.

**Vibrato.** Evaluate the current phase before advancing the wrapping 16-bit accumulator. For ordinary fast tonal modulation add `1024(x+1)`. In tick-based and noise modulation divide `x` by 3 into quotient and remainder. The remainder selects a base period of 96, 72 or 64 updates respectively. The phase increment is `round(65536 × 2^quotient / period)`. An active vibrato receiving `V00` stops advancing and requests a frequency refresh. On a fresh start use phase zero if the instrument phase bit is set. Otherwise use half a cycle, except for the ramp which starts at phase `$FC00` and reverses direction. In that reversed case complement the increment’s high byte and negate its low byte independently, with no carry between bytes.

Let `u = floor(phase/1024)`. Shape 0 is a triangle joining the points (0,0), (16,32), (32,0), (48,−32), (64,0). Shape 1 is `u−32`. Shape 2 is +32 for the first half and −32 for the second. The fourth control region gives zero. Multiply by the depth factor. For `y=0…3` use `y+1`. For `y=4,5` use 6 and 8. For `y=6…11` use `4(y−3)`. For `y=12…15` use `8(y−7)`. Noise reduces the signed result by five binary places before using it as an index delta.

Evidence includes the command dispatch in [bank 2](../symbols/bank02.sym), `SndAdvanceChanPos`, `FxCmd_K`, `FxCmd_R`, `SndResetPitchState`, `SndUpdateWavFreq`, `FxCmd_T`, and the interpolation, modulation and timer paths in [bank 0](../symbols/bank00.sym).

### 4.5 DMG register mapping

Registers below are CPU addresses. Route the four hardware channels through `$FF25` (NR51), bit `c` for right and `c+4` for left. Preserve other channels' bits. `$FF24` (NR50) holds left volume in bits 6–4 and right volume in bits 2–0. `$FF26` bit 7 powers the APU.

| Voice | Register mapping and trigger |
|---|---|
| PU1 | `$FF10` sweep, `$FF11` duty and length, `$FF12` envelope, `$FF13–14` frequency and control |
| PU2 | `$FF16–19` as PU1 without sweep |
| WAV, kit, speech | `$FF1A` DAC enable bit 7, `$FF1B` length, `$FF1C` level, `$FF1D–1E` frequency and control. Wave RAM occupies `$FF30–3F`. |
| NOI | `$FF20` length, `$FF21` envelope, `$FF22` polynomial counter, `$FF23` trigger and length enable |

For a pulse or wave period `P`, write the low eight bits then high three bits. The high register also carries length enable in bit 6 and trigger in bit 7. Ordinary pitch updates omit the trigger. Pulse frequency is `131072/(2048−P)` Hz and wave frequency `65536/(2048−P)` Hz. For software envelopes the initial hardware envelope control is `16 × level + 8`. On a normal wave upload disable the DAC, write the 16 packed bytes, re-enable the DAC and restore frequency and trigger. Timing of live DAC updates matters for an emulator.

**Noise without a lookup table.** Subtract one from a nonzero noise note. Use index 0–119 and wrap signed modulation by 120. Generate candidate shift values 0–13 and divisor codes 0–7. Assign each pair the key `(code == 0 ? 1 : 2 × code) × 2^shift`. For equal keys retain the **largest shift**. Sort the resulting 60 keys in descending order. Index into that order with `index mod 60`. Put the selected shift in bits 7–4 of NR43, the code in bits 2–0 and set bit 3 for indexes 60–119. This reproduces all 120 polynomial settings. Safe mode retriggers after a pitch change. In free mode the transition from the first half to the second also retriggers.

## 5. Writer and player acceptance checks

### A small independent fixture

1. Begin with 32768 zeroed bytes. Fill the legal sequence cells, chain phrase plane, phrase instrument plane and bookmark slots with `$FF`. Put `rb` in all three marker locations, revision 22 at the end, tempo 120 in numeric mode and a space in the work marker. Give each groove a first entry of 6.
2. Put chain 0 on PU1 at song row 0. Put phrase 0 at chain 0 step 0. Mark both bitmap bits and instrument 0 allocated. In pulse record 0 set node 1 to level 12, rate 0, sweep to `$7F` and output to both sides with duty code 2. Leave length unlimited and the table disabled.
3. Set phrase 0 row 0 to note 1 and instrument 0. Put command K with value zero on row 4. Expect a note at the first consumed row and a kill 24 ticks later. Verify the first period is 44 and the trigger routes PU1 to both sides.
4. Compress the image. Export the name `TEST` padded to eight bytes, revision counter zero, and the blocks. Build a separate save with an identical working image and slot 0 holding the same stream. Confirm both decode to exactly the original song. Repeat after moving the second block to a nonadjacent free block and repairing its link and ownership.
5. Check that a literal marker adjacent to a link does not create a spurious jump. Reject a link to the current block, a link to another slot and an expansion past the song end. Changing a stored slot alone must leave the working image byte-identical.

### Evidence limits

The [accepted manifest](../tools/match/functions.json) verifies compiled function bytes against the owner's local 9.4.2 image. This does not test a new implementation. A compatibility claim should compare decoded songs after an actual device save/load and compare time-stamped APU writes before comparing PCM. In particular, alternate tuning and DRUM periods, divider-dependent random seeding, slide-rate selection, external synchronization, live wave rewrites, kit mixing curves, speech assets and analog DMG envelope behavior need independent reference traces. The stored-wave path avoids dependence on the editor's source waveform library. The specification does not establish sample-identical rendering of every project.
