; =============================================================================
; Chiptunes Multi-Song NES Jukebox Player (iNES Mapper 2 / UNROM, 6502)
; Assembled with ca65 / ld65 into the fixed last PRG bank ($C000-$FFFF).
;
; Hardware targets: Real NES/Famicom + EverDrive N8/Pro, Analogue Nt mini Noir,
; Mesen, FCEUX, Nestopia, OpenEmu, Delta.
;
; Fixed Metadata Block ($E000-$E8FF, patched by src/nes-rom.js):
;   $E000       : track_count (1..32)
;   $E001       : max_prg_bank (prgBanks - 2)
;   $E002-$E01F : playlist_title (28 ASCII chars, space-padded + 2 pad bytes)
;   $E020-$E03F : track_start_bank[32]
;   $E040-$E05F : track_start_lo[32]
;   $E060-$E07F : track_start_hi[32]
;   $E080-$E09F : track_loop_bank[32] ($FF = auto-advance to next track)
;   $E0A0-$E0BF : track_loop_lo[32]
;   $E0C0-$E0DF : track_loop_hi[32]
;   $E100-$E4FF : track_titles[32 * 32]  (32 ASCII chars each, cols 0..23 shown)
;   $E500-$E8FF : track_artists[32 * 32] (32 ASCII chars each, cols 0..23 shown)
;
; Bankable APU Stream Format (in switchable $8000-$BFFF banks):
;   $00..$15, <val> : Write <val> to $4000 + cmd (APU registers $4000-$4013, $4015)
;   $80..$FE        : End of frame, wait (cmd - $7F) frames (1..127 frames)
;   $FF             : End of track (loop if loop_bank != $FF, else next track)
; =============================================================================

PPUCTRL   = $2000
PPUMASK   = $2001
PPUSTATUS = $2002
PPUSCROLL = $2005
PPUADDR   = $2006
PPUDATA   = $2007

APUBASE   = $4000
APUSTATUS = $4015
JOY1      = $4016
APUFRAME  = $4017

; Fixed metadata addresses (populated by src/nes-rom.js)
META_COUNT      = $E000
META_MAXBANK    = $E001
META_PLTITLE    = $E002
META_START_BANK = $E020
META_START_LO   = $E040
META_START_HI   = $E060
META_LOOP_BANK  = $E080
META_LOOP_LO    = $E0A0
META_LOOP_HI    = $E0C0
META_TITLES     = $E100
META_ARTISTS    = $E500

; Controller bit masks (bit 7..0 = A, B, Select, Start, Up, Down, Left, Right)
BTN_A      = $80
BTN_B      = $40
BTN_SELECT = $20
BTN_START  = $10
BTN_UP     = $08
BTN_DOWN   = $04
BTN_LEFT   = $02
BTN_RIGHT  = $01

; Tile IDs in CHR-RAM
TILE_SPACE = $00
TILE_BAR   = $08
TILE_RULE  = $09
TILE_PLAY  = $0A
TILE_PAUSE = $0B

; =============================================================================
; Zero-Page Variables ($00-$3F)
; =============================================================================
.segment "ZEROPAGE"
vblank_flag:    .res 1
ppu_busy:       .res 1
frame_cnt:      .res 1

cur_track:      .res 1
scroll_top:     .res 1
paused:         .res 1
need_redraw:    .res 1

pad_cur:        .res 1
pad_prev:       .res 1
pad_new:        .res 1

cur_bank:       .res 1
stream_ptr:     .res 2
wait_frames:    .res 1

vu_p1:          .res 1
vu_p2:          .res 1
vu_tr:          .res 1
vu_no:          .res 1
p1_vol:         .res 1
p2_vol:         .res 1
tri_on:         .res 1
no_vol:         .res 1

tmp0:           .res 1
tmp1:           .res 1
tmp2:           .res 1
tmp3:           .res 1
src_ptr:        .res 2
ppu_lo:         .res 1
ppu_hi:         .res 1

; RAM shadow copy of APU registers ($0200-$0217)
APU_SHADOW = $0200

; =============================================================================
; Fixed PRG Bank ($C000-$DFFF)
; =============================================================================
.segment "CODE"

; Bus-conflict-free UNROM bank table (32 banks = 512 KiB max)
bank_table:
    .byte  0,  1,  2,  3,  4,  5,  6,  7
    .byte  8,  9, 10, 11, 12, 13, 14, 15
    .byte 16, 17, 18, 19, 20, 21, 22, 23
    .byte 24, 25, 26, 27, 28, 29, 30, 31

; -----------------------------------------------------------------------------
; Reset Vector Entry
; -----------------------------------------------------------------------------
reset:
    sei
    cld
    ldx #$40
    stx APUFRAME        ; Disable APU frame IRQ
    ldx #$FF
    txs                 ; Stack at $01FF
    inx                 ; X = 0
    stx PPUCTRL         ; Disable NMI
    stx PPUMASK         ; Disable rendering
    stx $4010           ; Disable DMC IRQ

    ; Wait VBlank #1
@vb1:
    bit PPUSTATUS
    bpl @vb1

    ; Clear Zero Page and $0200-$07FF RAM
    lda #$00
    tax
@clr_ram:
    sta $0000, x
    sta $0200, x
    sta $0300, x
    sta $0400, x
    sta $0500, x
    sta $0600, x
    sta $0700, x
    inx
    bne @clr_ram

    ; Wait VBlank #2 (PPU warm-up complete)
@vb2:
    bit PPUSTATUS
    bpl @vb2

    lda #$01
    sta ppu_busy

    jsr silence_apu
    jsr load_chr_ram
    jsr load_palettes
    jsr clear_nametable
    jsr draw_static_chrome

    ; Start track 0
    lda #$00
    sta cur_track
    sta scroll_top
    sta paused
    jsr start_track
    jsr draw_track_list
    jsr draw_now_playing

    ; Reset scroll and enable NMI + BG rendering
    lda #$00
    sta ppu_busy
    bit PPUSTATUS
    sta PPUSCROLL
    sta PPUSCROLL
    lda #$80            ; NMI on, BG pattern table $0000, NT $2000
    sta PPUCTRL
    lda #$0A            ; Show BG + leftmost 8px BG
    sta PPUMASK

; -----------------------------------------------------------------------------
; Main 60 Hz Loop
; -----------------------------------------------------------------------------
main_loop:
    lda vblank_flag
    beq main_loop
    lda #$00
    sta vblank_flag
    inc frame_cnt

    jsr poll_controller
    jsr handle_input

    lda need_redraw
    beq @step_audio
    jsr redraw_ui_safe
    lda #$00
    sta need_redraw

@step_audio:
    lda paused
    bne @decay_only
    jsr step_apu_frame
    ; Gentle VU decay every 2nd frame
    lda frame_cnt
    and #$01
    bne main_loop
    jsr decay_vus
    jmp main_loop

@decay_only:
    jsr decay_vus
    jmp main_loop

; -----------------------------------------------------------------------------
; NMI Handler (VBlank: update live 4-channel VU bars + status icon)
; -----------------------------------------------------------------------------
nmi:
    pha
    txa
    pha
    tya
    pha

    lda ppu_busy
    bne @nmi_done

    bit PPUSTATUS

    ; Update Play/Pause icon at row 19, col 2 ($2000 + 19*32 + 2 = $2262)
    lda #$22
    sta PPUADDR
    lda #$62
    sta PPUADDR
    lda paused
    bne @ico_pause
    lda #TILE_PLAY
    jmp @ico_wr
@ico_pause:
    lda #TILE_PAUSE
@ico_wr:
    sta PPUDATA

    ; Row 21, col 6 ($22A6): P1 VU bar (15 tiles)
    lda #$22
    sta PPUADDR
    lda #$A6
    sta PPUADDR
    lda vu_p1
    jsr draw_vu_row

    ; Row 22, col 6 ($22C6): P2 VU bar (15 tiles)
    lda #$22
    sta PPUADDR
    lda #$C6
    sta PPUADDR
    lda vu_p2
    jsr draw_vu_row

    ; Row 23, col 6 ($22E6): TR VU bar (15 tiles)
    lda #$22
    sta PPUADDR
    lda #$E6
    sta PPUADDR
    lda vu_tr
    jsr draw_vu_row

    ; Row 24, col 6 ($2306): NO VU bar (15 tiles)
    lda #$23
    sta PPUADDR
    lda #$06
    sta PPUADDR
    lda vu_no
    jsr draw_vu_row

    ; Restore scroll & PPUCTRL
    lda #$00
    sta PPUSCROLL
    sta PPUSCROLL
    lda #$80
    sta PPUCTRL

@nmi_done:
    lda #$01
    sta vblank_flag

    pla
    tay
    pla
    tax
    pla
irq:
    rti

; Draws 15 tiles for a VU level in A (0..15)
draw_vu_row:
    sta tmp0
    ldx #$00
@vu_lp:
    cpx tmp0
    bcs @vu_emp
    lda #TILE_BAR
    jmp @vu_put
@vu_emp:
    lda #TILE_SPACE
@vu_put:
    sta PPUDATA
    inx
    cpx #15
    bne @vu_lp
    rts

; -----------------------------------------------------------------------------
; UNROM Bus-Conflict-Free Bank Switch (A = target bank)
; -----------------------------------------------------------------------------
switch_bank:
    and #$1F
    sta cur_bank
    tax
    lda bank_table, x
    sta bank_table, x
    rts

; -----------------------------------------------------------------------------
; Silence APU cleanly
; -----------------------------------------------------------------------------
silence_apu:
    lda #$00
    sta APUSTATUS
    ldx #$00
@sil_lp:
    sta APUBASE, x
    sta APU_SHADOW, x
    inx
    cpx #$14
    bne @sil_lp
    lda #$0F
    sta APUSTATUS
    sta APU_SHADOW + $15
    lda #$40
    sta APUFRAME
    lda #$00
    sta vu_p1
    sta vu_p2
    sta vu_tr
    sta vu_no
    sta p1_vol
    sta p2_vol
    sta tri_on
    sta no_vol
    rts

; -----------------------------------------------------------------------------
; Start Track in cur_track
; -----------------------------------------------------------------------------
start_track:
    jsr silence_apu
    ldx cur_track
    lda META_START_LO, x
    sta stream_ptr
    lda META_START_HI, x
    sta stream_ptr + 1
    lda META_START_BANK, x
    jsr switch_bank
    lda #$00
    sta wait_frames
    sta paused

    ; Keep cur_track inside visible 12-row window [scroll_top .. scroll_top+11]
    lda cur_track
    cmp scroll_top
    bcs @chk_bot
    sta scroll_top
    rts
@chk_bot:
    sec
    sbc scroll_top
    cmp #12
    bcc @win_ok
    lda cur_track
    sec
    sbc #11
    sta scroll_top
@win_ok:
    rts

; -----------------------------------------------------------------------------
; Read next byte from bankable stream ($8000-$BFFF, auto-wraps to next bank)
; Returns byte in A; preserves X
; -----------------------------------------------------------------------------
read_stream_byte:
    ldy #$00
    lda (stream_ptr), y
    pha
    inc stream_ptr
    bne @rs_ok
    inc stream_ptr + 1
    lda stream_ptr + 1
    cmp #$C0
    bcc @rs_ok
    lda #$80
    sta stream_ptr + 1
    lda cur_bank
    clc
    adc #$01
    jsr switch_bank
@rs_ok:
    pla
    rts

; -----------------------------------------------------------------------------
; Step 1 60 Hz APU Frame from Compressed Stream
; -----------------------------------------------------------------------------
step_apu_frame:
    lda wait_frames
    beq @cmd_loop
    dec wait_frames
    rts

@cmd_loop:
    jsr read_stream_byte
    cmp #$FF
    bne @not_end
    jmp @track_end
@not_end:
    cmp #$80
    bcc @not_wait
    jmp @frame_wait
@not_wait:
    cmp #$16
    bcs @cmd_loop       ; Ignore unknown command bytes safely

    ; Register write: A = reg offset ($00..$15)
    tax
    jsr read_stream_byte
    cpx #$15
    bne @norm_reg
    and #$0F            ; Mask out DPCM bit 4 (no raw samples in fixed bank)
@norm_reg:
    sta APUBASE, x
    sta APU_SHADOW, x

    ; Drive live 4-channel VU meters from actual APU register writes
    cpx #$00
    bne @chk_r3
    and #$0F
    sta p1_vol
    beq @cmd_loop
    sta vu_p1
    jmp @cmd_loop
@chk_r3:
    cpx #$03
    bne @chk_r4
    lda p1_vol
    bne @set_v1
    lda #$0C
@set_v1:
    sta vu_p1
    jmp @cmd_loop
@chk_r4:
    cpx #$04
    bne @chk_r7
    and #$0F
    sta p2_vol
    beq @cmd_loop
    sta vu_p2
    jmp @cmd_loop
@chk_r7:
    cpx #$07
    bne @chk_r8
    lda p2_vol
    bne @set_v2
    lda #$0C
@set_v2:
    sta vu_p2
    jmp @cmd_loop
@chk_r8:
    cpx #$08
    bne @chk_rb
    and #$7F
    sta tri_on
    beq @clr_vt
    lda #$0E
    sta vu_tr
    jmp @cmd_loop
@clr_vt:
    lda #$00
    sta vu_tr
    jmp @cmd_loop
@chk_rb:
    cpx #$0B
    bne @chk_rc
    lda tri_on
    bne @set_vtb
    jmp @cmd_loop
@set_vtb:
    lda #$0E
    sta vu_tr
    jmp @cmd_loop
@chk_rc:
    cpx #$0C
    bne @chk_rf
    and #$0F
    sta no_vol
    bne @set_vnc
    jmp @cmd_loop
@set_vnc:
    sta vu_no
    jmp @cmd_loop
@chk_rf:
    cpx #$0F
    beq @do_rf
    jmp @cmd_loop
@do_rf:
    lda no_vol
    bne @set_vn
    lda #$0A
@set_vn:
    sta vu_no
    jmp @cmd_loop

@frame_wait:
    ; cmd = $80..$FE -> wait (cmd - $7F) frames total, so remaining = cmd - $80
    sec
    sbc #$80
    sta wait_frames
    rts

@track_end:
    ; Check loop bank: if != $FF and single-track ROM, loop; otherwise auto-advance
    lda META_COUNT
    cmp #$02
    bcc @try_loop
    jsr next_track
    rts
@try_loop:
    ldx cur_track
    lda META_LOOP_BANK, x
    cmp #$FF
    beq @restart_cur
    jsr switch_bank
    ldx cur_track
    lda META_LOOP_LO, x
    sta stream_ptr
    lda META_LOOP_HI, x
    sta stream_ptr + 1
    lda #$00
    sta wait_frames
    rts
@restart_cur:
    jsr start_track
    rts

; Decay 4 VU meters smoothly
decay_vus:
    ldx #$00
@dec_lp:
    lda vu_p1, x
    beq @dec_nx
    sec
    sbc #$01
    sta vu_p1, x
@dec_nx:
    inx
    cpx #$04
    bne @dec_lp
    rts

; -----------------------------------------------------------------------------
; Controller Polling ($4016) & Input Handling
; -----------------------------------------------------------------------------
poll_controller:
    lda pad_cur
    sta pad_prev

    lda #$01
    sta JOY1
    lda #$00
    sta JOY1
    ldx #$08
@rd_lp:
    lda JOY1
    lsr a
    rol pad_cur
    dex
    bne @rd_lp

    lda pad_prev
    eor #$FF
    and pad_cur
    sta pad_new
    rts

handle_input:
    lda pad_new
    beq @in_done

    ; Up or Left -> previous track
    and #(BTN_UP | BTN_LEFT)
    beq @chk_dn
    jsr prev_track
    rts

@chk_dn:
    lda pad_new
    and #(BTN_DOWN | BTN_RIGHT)
    beq @chk_play
    jsr next_track
    rts

@chk_play:
    lda pad_new
    and #(BTN_A | BTN_START)
    beq @in_done
    lda paused
    eor #$01
    sta paused
    beq @do_resume
    ; Pause: mute APU
    lda #$00
    sta APUSTATUS
    rts
@do_resume:
    ; Resume: re-enable APU channels and restore shadowed registers
    lda #$0F
    sta APUSTATUS
    ldx #$00
@res_lp:
    lda APU_SHADOW, x
    sta APUBASE, x
    inx
    cpx #$10
    bne @res_lp
@in_done:
    rts

next_track:
    lda cur_track
    clc
    adc #$01
    cmp META_COUNT
    bcc @nt_set
    lda #$00
@nt_set:
    sta cur_track
    jsr start_track
    lda #$01
    sta need_redraw
    rts

prev_track:
    lda cur_track
    bne @pt_dec
    lda META_COUNT
@pt_dec:
    sec
    sbc #$01
    sta cur_track
    jsr start_track
    lda #$01
    sta need_redraw
    rts

; -----------------------------------------------------------------------------
; Safe Full UI Redraw (disables rendering for 1 frame, redraws list + artist)
; -----------------------------------------------------------------------------
redraw_ui_safe:
    lda #$01
    sta ppu_busy
    lda #$00
    sta PPUMASK
    jsr draw_track_list
    jsr draw_now_playing
    bit PPUSTATUS
    lda #$00
    sta PPUSCROLL
    sta PPUSCROLL
    lda #$80
    sta PPUCTRL
    lda #$0A
    sta PPUMASK
    lda #$00
    sta ppu_busy
    rts

; -----------------------------------------------------------------------------
; CHR-RAM Upload (1bpp -> 2bpp expansion into PPU $0000-$05FF)
; -----------------------------------------------------------------------------
load_chr_ram:
    bit PPUSTATUS
    lda #$00
    sta PPUADDR
    sta PPUADDR

    ; Upload 12 special tiles ($00..$0B):
    ;   $00..$08, $0A..$0B -> Color 2 (Plane 0 = 0, Plane 1 = pattern)
    ;   $09 (rule)         -> Color 3 (Plane 0 = pattern, Plane 1 = pattern)
    lda #<tiles_special
    sta src_ptr
    lda #>tiles_special
    sta src_ptr + 1
    ldx #$00
@sp_tile:
    cpx #TILE_RULE
    beq @sp_c3
    ; Plane 0 = 0
    lda #$00
    ldy #$08
@sp_z0:
    sta PPUDATA
    dey
    bne @sp_z0
    ; Plane 1 = pattern
    ldy #$00
@sp_p1:
    lda (src_ptr), y
    sta PPUDATA
    iny
    cpy #$08
    bne @sp_p1
    jmp @sp_adv
@sp_c3:
    ; Plane 0 = pattern
    ldy #$00
@sp_c3a:
    lda (src_ptr), y
    sta PPUDATA
    iny
    cpy #$08
    bne @sp_c3a
    ; Plane 1 = pattern
    ldy #$00
@sp_c3b:
    lda (src_ptr), y
    sta PPUDATA
    iny
    cpy #$08
    bne @sp_c3b
@sp_adv:
    lda src_ptr
    clc
    adc #$08
    sta src_ptr
    bcc @sp_nc
    inc src_ptr + 1
@sp_nc:
    inx
    cpx #12
    bne @sp_tile

    ; Zero tiles $0C..$1F (20 tiles * 16 bytes = 320 bytes)
    ldx #20
@gap_t:
    lda #$00
    ldy #16
@gap_b:
    sta PPUDATA
    dey
    bne @gap_b
    dex
    bne @gap_t

    ; Upload 64 ASCII glyphs ($20..$5F) as Color 1 (Plane 0 = glyph, Plane 1 = 0)
    lda #<font_ascii
    sta src_ptr
    lda #>font_ascii
    sta src_ptr + 1
    ldx #64
@fn_tile:
    ldy #$00
@fn_p0:
    lda (src_ptr), y
    sta PPUDATA
    iny
    cpy #$08
    bne @fn_p0
    lda #$00
    ldy #$08
@fn_p1:
    sta PPUDATA
    dey
    bne @fn_p1
    lda src_ptr
    clc
    adc #$08
    sta src_ptr
    bcc @fn_nc
    inc src_ptr + 1
@fn_nc:
    dex
    bne @fn_tile
    rts

; -----------------------------------------------------------------------------
; Palettes ($3F00-$3F0F)
; -----------------------------------------------------------------------------
load_palettes:
    bit PPUSTATUS
    lda #$3F
    sta PPUADDR
    lda #$00
    sta PPUADDR
    ldx #$00
@pal_lp:
    lda palette_data, x
    sta PPUDATA
    inx
    cpx #16
    bne @pal_lp
    rts

palette_data:
    .byte $0F, $30, $16, $00    ; Pal 0: Obsidian bg, White text, NES crimson VU, Dim gray rule
    .byte $0F, $26, $30, $10    ; Pal 1: Header crimson-coral accent
    .byte $0F, $2C, $30, $10    ; Pal 2: Active highlight cyan
    .byte $0F, $10, $00, $30    ; Pal 3: Dim gray legend

; -----------------------------------------------------------------------------
; Clear Nametable $2000 (960 tiles + 64 attribute bytes)
; -----------------------------------------------------------------------------
clear_nametable:
    bit PPUSTATUS
    lda #$20
    sta PPUADDR
    lda #$00
    sta PPUADDR
    lda #TILE_SPACE
    ldx #$04
    ldy #$00
@clr_nt:
    sta PPUDATA
    iny
    bne @clr_nt
    dex
    bne @clr_nt

    ; Set attributes: rows 0..3 -> Pal 1 ($55), rows 24..27 -> Pal 3 ($FF)
    bit PPUSTATUS
    lda #$23
    sta PPUADDR
    lda #$C0
    sta PPUADDR
    ; Attr row 0 (tile rows 0..3): palette 1
    lda #$55
    ldx #$08
@at0:
    sta PPUDATA
    dex
    bne @at0
    ; Attr rows 1..5 (tile rows 4..23): palette 0
    lda #$00
    ldx #40
@at1:
    sta PPUDATA
    dex
    bne @at1
    ; Attr rows 6..7 (tile rows 24..29): top half pal 0 (row 24 NO VU), bottom half pal 3 (row 26 legend)
    ; Each attr byte: bits 0-1=TL, 2-3=TR, 4-5=BL, 6-7=BR -> $F0 = top pal 0, bottom pal 3
    lda #$F0
    ldx #$08
@at2:
    sta PPUDATA
    dex
    bne @at2
    lda #$FF
    ldx #$08
@at3:
    sta PPUDATA
    dex
    bne @at3
    rts

; -----------------------------------------------------------------------------
; Draw Static Chrome (Header title, dividers, VU channel labels, legend)
; -----------------------------------------------------------------------------
draw_static_chrome:
    ; Row 2, col 2 ($2042): Playlist Title (28 chars from META_PLTITLE)
    bit PPUSTATUS
    lda #$20
    sta PPUADDR
    lda #$42
    sta PPUADDR
    ldx #$00
@hdr_lp:
    lda META_PLTITLE, x
    sta PPUDATA
    inx
    cpx #28
    bne @hdr_lp

    ; Row 3, col 2 ($2062): Horizontal rule (28 tiles)
    lda #$20
    sta PPUADDR
    lda #$62
    sta PPUADDR
    lda #TILE_RULE
    ldx #28
@r1_lp:
    sta PPUDATA
    dex
    bne @r1_lp

    ; Row 18, col 2 ($2242): Horizontal rule (28 tiles)
    lda #$22
    sta PPUADDR
    lda #$42
    sta PPUADDR
    lda #TILE_RULE
    ldx #28
@r2_lp:
    sta PPUDATA
    dex
    bne @r2_lp

    ; VU channel labels (rows 21..24, col 2)
    ; Row 21 ($22A2): "P1:"
    lda #$22
    sta PPUADDR
    lda #$A2
    sta PPUADDR
    lda #'P'
    sta PPUDATA
    lda #'1'
    sta PPUDATA
    lda #':'
    sta PPUDATA

    ; Row 22 ($22C2): "P2:"
    lda #$22
    sta PPUADDR
    lda #$C2
    sta PPUADDR
    lda #'P'
    sta PPUDATA
    lda #'2'
    sta PPUDATA
    lda #':'
    sta PPUDATA

    ; Row 23 ($22E2): "TR:"
    lda #$22
    sta PPUADDR
    lda #$E2
    sta PPUADDR
    lda #'T'
    sta PPUDATA
    lda #'R'
    sta PPUDATA
    lda #':'
    sta PPUDATA

    ; Row 24 ($2302): "NO:"
    lda #$23
    sta PPUADDR
    lda #$02
    sta PPUADDR
    lda #'N'
    sta PPUDATA
    lda #'O'
    sta PPUDATA
    lda #':'
    sta PPUDATA

    ; Row 26, col 2 ($2342): Controls legend
    lda #$23
    sta PPUADDR
    lda #$42
    sta PPUADDR
    ldx #$00
@leg_lp:
    lda str_legend, x
    beq @leg_done
    sta PPUDATA
    inx
    bne @leg_lp
@leg_done:
    rts

str_legend:
    .byte "UP/DN:TRACK A:PLAY L/R:SKIP", 0

; -----------------------------------------------------------------------------
; Draw 12-Row Track List Window (rows 5..16, starting at scroll_top)
; -----------------------------------------------------------------------------
draw_track_list:
    ; Starting nametable address: $2000 + 5*32 + 2 = $20A2
    lda #$A2
    sta ppu_lo
    lda #$20
    sta ppu_hi

    lda #$00
    sta tmp1            ; row counter 0..11
@tl_row:
    bit PPUSTATUS
    lda ppu_hi
    sta PPUADDR
    lda ppu_lo
    sta PPUADDR

    lda scroll_top
    clc
    adc tmp1
    sta tmp2            ; track index
    cmp META_COUNT
    bcs @tl_blank

    ; Cursor '>' if tmp2 == cur_track
    cmp cur_track
    bne @tl_nocur
    lda #'>'
    jmp @tl_putcur
@tl_nocur:
    lda #' '
@tl_putcur:
    sta PPUDATA
    lda #' '
    sta PPUDATA

    ; 2-digit 1-based track number (01..32)
    lda tmp2
    clc
    adc #$01
    jsr write_dec2
    lda #' '
    sta PPUDATA

    ; Compute src_ptr = META_TITLES + tmp2 * 32
    lda tmp2
    jsr calc_meta_offset
    lda src_ptr + 1
    clc
    adc #>META_TITLES
    sta src_ptr + 1

    ; Write 23 characters of track title
    ldy #$00
@tl_ch:
    lda (src_ptr), y
    sta PPUDATA
    iny
    cpy #23
    bne @tl_ch
    jmp @tl_next

@tl_blank:
    lda #TILE_SPACE
    ldx #28
@tl_blp:
    sta PPUDATA
    dex
    bne @tl_blp

@tl_next:
    ; Advance PPU row by 32 bytes
    lda ppu_lo
    clc
    adc #32
    sta ppu_lo
    bcc @tl_nc
    inc ppu_hi
@tl_nc:
    inc tmp1
    lda tmp1
    cmp #12
    bne @tl_row
    rts

; -----------------------------------------------------------------------------
; Draw Now Playing Bar (row 19, col 2: $2262)
; Format: [icon] "01/12 " + 20-char artist
; -----------------------------------------------------------------------------
draw_now_playing:
    bit PPUSTATUS
    lda #$22
    sta PPUADDR
    lda #$62
    sta PPUADDR

    lda paused
    bne @np_p
    lda #TILE_PLAY
    jmp @np_ic
@np_p:
    lda #TILE_PAUSE
@np_ic:
    sta PPUDATA
    lda #' '
    sta PPUDATA

    lda cur_track
    clc
    adc #$01
    jsr write_dec2
    lda #'/'
    sta PPUDATA
    lda META_COUNT
    jsr write_dec2
    lda #' '
    sta PPUDATA

    lda cur_track
    jsr calc_meta_offset
    lda src_ptr + 1
    clc
    adc #>META_ARTISTS
    sta src_ptr + 1

    ldy #$00
@np_art:
    lda (src_ptr), y
    sta PPUDATA
    iny
    cpy #20
    bne @np_art
    rts

; Write A (0..99) as two ASCII digits to PPUDATA
write_dec2:
    ldx #$00
@d_lp:
    cmp #10
    bcc @d_out
    sec
    sbc #10
    inx
    jmp @d_lp
@d_out:
    pha
    txa
    clc
    adc #'0'
    sta PPUDATA
    pla
    clc
    adc #'0'
    sta PPUDATA
    rts

; Compute src_ptr = A * 32 (A in 0..31 -> 0..992)
calc_meta_offset:
    sta src_ptr
    lda #$00
    sta src_ptr + 1
    asl src_ptr
    rol src_ptr + 1
    asl src_ptr
    rol src_ptr + 1
    asl src_ptr
    rol src_ptr + 1
    asl src_ptr
    rol src_ptr + 1
    asl src_ptr
    rol src_ptr + 1
    rts

; =============================================================================
; 1bpp Tile & 8x8 ASCII Font Data (76 tiles * 8 bytes = 608 bytes)
; =============================================================================
tiles_special:
    ; $00: blank
    .byte $00,$00,$00,$00,$00,$00,$00,$00
    ; $01..$07: partial horizontal bars
    .byte $00,$80,$80,$80,$80,$80,$00,$00
    .byte $00,$C0,$C0,$C0,$C0,$C0,$00,$00
    .byte $00,$E0,$E0,$E0,$E0,$E0,$00,$00
    .byte $00,$F0,$F0,$F0,$F0,$F0,$00,$00
    .byte $00,$F8,$F8,$F8,$F8,$F8,$00,$00
    .byte $00,$FC,$FC,$FC,$FC,$FC,$00,$00
    .byte $00,$FE,$FE,$FE,$FE,$FE,$00,$00
    ; $08: segmented LED VU block
    .byte $00,$7E,$7E,$7E,$7E,$7E,$00,$00
    ; $09: thin horizontal divider rule
    .byte $00,$00,$00,$FF,$00,$00,$00,$00
    ; $0A: play triangle
    .byte $00,$40,$60,$70,$78,$70,$60,$40
    ; $0B: pause bars
    .byte $00,$66,$66,$66,$66,$66,$66,$00

; Crisp 8x8 ASCII bitmap font ($20 ' ' through $5F '_')
font_ascii:
    .byte $00,$00,$00,$00,$00,$00,$00,$00 ; $20 ' '
    .byte $18,$18,$18,$18,$18,$00,$18,$00 ; $21 '!'
    .byte $66,$66,$24,$00,$00,$00,$00,$00 ; $22 '"'
    .byte $36,$36,$7F,$36,$7F,$36,$36,$00 ; $23 '#'
    .byte $18,$3E,$60,$3C,$06,$7C,$18,$00 ; $24 '$'
    .byte $62,$64,$08,$10,$26,$46,$00,$00 ; $25 '%'
    .byte $38,$6C,$38,$76,$DC,$CC,$76,$00 ; $26 '&'
    .byte $18,$18,$30,$00,$00,$00,$00,$00 ; $27 '''
    .byte $0C,$18,$30,$30,$30,$18,$0C,$00 ; $28 '('
    .byte $30,$18,$0C,$0C,$0C,$18,$30,$00 ; $29 ')'
    .byte $00,$66,$3C,$FF,$3C,$66,$00,$00 ; $2A '*'
    .byte $00,$18,$18,$7E,$18,$18,$00,$00 ; $2B '+'
    .byte $00,$00,$00,$00,$00,$18,$18,$30 ; $2C ','
    .byte $00,$00,$00,$7E,$00,$00,$00,$00 ; $2D '-'
    .byte $00,$00,$00,$00,$00,$18,$18,$00 ; $2E '.'
    .byte $06,$0C,$18,$30,$60,$40,$00,$00 ; $2F '/'
    .byte $3C,$66,$6E,$76,$66,$66,$3C,$00 ; $30 '0'
    .byte $18,$38,$18,$18,$18,$18,$7E,$00 ; $31 '1'
    .byte $3C,$66,$06,$1C,$30,$60,$7E,$00 ; $32 '2'
    .byte $3C,$66,$06,$1C,$06,$66,$3C,$00 ; $33 '3'
    .byte $0C,$1C,$3C,$6C,$7E,$0C,$0C,$00 ; $34 '4'
    .byte $7E,$60,$7C,$06,$06,$66,$3C,$00 ; $35 '5'
    .byte $3C,$60,$7C,$66,$66,$66,$3C,$00 ; $36 '6'
    .byte $7E,$06,$0C,$18,$30,$30,$30,$00 ; $37 '7'
    .byte $3C,$66,$66,$3C,$66,$66,$3C,$00 ; $38 '8'
    .byte $3C,$66,$66,$3E,$06,$0C,$38,$00 ; $39 '9'
    .byte $00,$18,$18,$00,$18,$18,$00,$00 ; $3A ':'
    .byte $00,$18,$18,$00,$18,$18,$30,$00 ; $3B ';'
    .byte $0C,$18,$30,$60,$30,$18,$0C,$00 ; $3C '<'
    .byte $00,$00,$7E,$00,$7E,$00,$00,$00 ; $3D '='
    .byte $30,$18,$0C,$06,$0C,$18,$30,$00 ; $3E '>'
    .byte $3C,$66,$06,$1C,$18,$00,$18,$00 ; $3F '?'
    .byte $3C,$66,$6E,$6A,$6E,$60,$3C,$00 ; $40 '@'
    .byte $3C,$66,$66,$7E,$66,$66,$66,$00 ; $41 'A'
    .byte $7C,$66,$66,$7C,$66,$66,$7C,$00 ; $42 'B'
    .byte $3C,$66,$60,$60,$60,$66,$3C,$00 ; $43 'C'
    .byte $78,$6C,$66,$66,$66,$6C,$78,$00 ; $44 'D'
    .byte $7E,$60,$60,$7C,$60,$60,$7E,$00 ; $45 'E'
    .byte $7E,$60,$60,$7C,$60,$60,$60,$00 ; $46 'F'
    .byte $3C,$66,$60,$6E,$66,$66,$3E,$00 ; $47 'G'
    .byte $66,$66,$66,$7E,$66,$66,$66,$00 ; $48 'H'
    .byte $3C,$18,$18,$18,$18,$18,$3C,$00 ; $49 'I'
    .byte $1E,$0C,$0C,$0C,$6C,$6C,$38,$00 ; $4A 'J'
    .byte $66,$6C,$78,$70,$78,$6C,$66,$00 ; $4B 'K'
    .byte $60,$60,$60,$60,$60,$60,$7E,$00 ; $4C 'L'
    .byte $63,$77,$7F,$6B,$63,$63,$63,$00 ; $4D 'M'
    .byte $66,$76,$7E,$7E,$6E,$66,$66,$00 ; $4E 'N'
    .byte $3C,$66,$66,$66,$66,$66,$3C,$00 ; $4F 'O'
    .byte $7C,$66,$66,$7C,$60,$60,$60,$00 ; $50 'P'
    .byte $3C,$66,$66,$66,$6A,$6C,$36,$00 ; $51 'Q'
    .byte $7C,$66,$66,$7C,$6C,$66,$66,$00 ; $52 'R'
    .byte $3C,$66,$60,$3C,$06,$66,$3C,$00 ; $53 'S'
    .byte $7E,$18,$18,$18,$18,$18,$18,$00 ; $54 'T'
    .byte $66,$66,$66,$66,$66,$66,$3C,$00 ; $55 'U'
    .byte $66,$66,$66,$66,$66,$3C,$18,$00 ; $56 'V'
    .byte $63,$63,$63,$6B,$7F,$77,$63,$00 ; $57 'W'
    .byte $66,$66,$3C,$18,$3C,$66,$66,$00 ; $58 'X'
    .byte $66,$66,$66,$3C,$18,$18,$18,$00 ; $59 'Y'
    .byte $7E,$06,$0C,$18,$30,$60,$7E,$00 ; $5A 'Z'
    .byte $3C,$30,$30,$30,$30,$30,$3C,$00 ; $5B '['
    .byte $40,$60,$30,$18,$0C,$06,$00,$00 ; $5C '\'
    .byte $3C,$0C,$0C,$0C,$0C,$0C,$3C,$00 ; $5D ']'
    .byte $18,$3C,$66,$00,$00,$00,$00,$00 ; $5E '^'
    .byte $00,$00,$00,$00,$00,$00,$7E,$00 ; $5F '_'

; =============================================================================
; 6502 Hardware Interrupt Vectors ($FFFA-$FFFF)
; =============================================================================
.segment "VECTORS"
    .word nmi
    .word reset
    .word irq
