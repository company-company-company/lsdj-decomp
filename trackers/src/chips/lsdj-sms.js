// Native Sega Master System / Game Gear LSDj-SMS Engine (src/chips/lsdj-sms.js)
// Built from scratch for Texas Instruments SN76489 PSG (+ optional Japanese SMS YM2413 OPLL FM):
//   - SQ1: Crisp PSG Lead with 60 Hz attenuation envelope table
//   - SQ2: PSG 60 Hz Chord Arpeggio / Harmony voice
//   - SQ3 + NOI (CH3-Linked Periodic Bass!): Exploits SN76489's signature hardware trick
//     (noise reg 0xE3 links periodic LFSR to SQ3's 10-bit divider for deep metallic Sega bass!)
//   - NOI: Switches to white noise (0xE4/0xE5) for snares & hats, then returns to CH3-linked bass
//   - Exports BOTH VGM 1.50 (.vgm) AND a real bootable 32 KiB Z80 Master System cartridge (.sms)
//     with standard "TMR SEGA" header ($7FF0) & exact 16-bit Sega ROM checksum ($7FFA)!

import {
  createChipSong,
  extractMusicalRoles,
  flattenChipSong,
  packFlatStepsToHierarchy,
  normalizeTimbreProfile,
  midiToHz,
  clamp,
} from "./tracker-core.js";
import { AsmZ80 } from "./asm-cpu.js";
import { buildSmsVdpFont4bpp } from "./rom-font.js";

function writeU32LE(arr, off, val) {
  arr[off] = val & 0xff;
  arr[off + 1] = (val >>> 8) & 0xff;
  arr[off + 2] = (val >>> 16) & 0xff;
  arr[off + 3] = (val >>> 24) & 0xff;
}

function buildSmsVgm(cmdBytes, totalSamples, { ym2413 = false } = {}) {
  const headerLen = 0x40;
  const totalLen = headerLen + cmdBytes.length;
  const out = new Uint8Array(totalLen);
  out[0] = 0x56; out[1] = 0x67; out[2] = 0x6d; out[3] = 0x20;
  writeU32LE(out, 0x04, totalLen - 4);
  writeU32LE(out, 0x08, 0x00000150);
  writeU32LE(out, 0x0c, 3579545); // SN76489 PSG clock
  if (ym2413) writeU32LE(out, 0x10, 3579545); // Optional Japanese SMS YM2413 OPLL clock
  writeU32LE(out, 0x18, totalSamples);
  writeU32LE(out, 0x24, 60);
  writeU32LE(out, 0x34, headerLen - 0x34);
  out.set(cmdBytes, headerLen);
  return out;
}

/**
 * Build a genuine bootable 32 KiB Z80 Sega Master System (.sms) ROM with a native
 * Z80 Pattern-Call Bytecode Sequencer VM (Order Table -> Deduplicated Bar Patterns -> RET -> Loop).
 * Drives SN76489 PSG ($7F) + optional Japanese SMS YM2413 OPLL FM ($F0/$F1) on every 60 Hz VBlank IRQ.
 * Includes standard "TMR SEGA" header at $7FF0 and exact 16-bit Sega ROM checksum at $7FFA.
 */
export function buildSmsBytecodeRom(order, barPatterns, title = "LSDJ-SMS") {
  const ROM_SIZE = 32768;
  const rom = new Uint8Array(ROM_SIZE);
  const asm = new AsmZ80(0x0000);
  // SMS Work RAM: $C000=order_idx, $C001=playing(1/0), $C002=prev_joy,
  // $C003=cursor(0..3), $C004=mute_mask(0x0F), $C005=transpose(0..24, 12=0ST), $C006=dirty_ui
  asm
    .di()
    .im1()
    .ldSp(0xdff0)
    .jp("init_cont")

    // Z80 Maskable Interrupt vector at $0038 (VDP VBlank ack + RETI)
    .padTo(0x0038, 0x00)
    .pushAF()
    .inImm(0xbf)
    .popAF()
    .ei()
    .reti()

    .label("init_cont")
    // Init VDP Mode 4 registers via $BF
    .ldHL("vdp_regs")
    .ldB(22)
    .ldC(0xbf)
    .label("vr_loop")
    .ldAFromHL().incHL().outImm(0xbf)
    .djnz("vr_loop")
    // Load CRAM palette (color 0=deep teal bg, 1=bright white text, 2=purple accent)
    .ldA(0x00).outImm(0xbf).ldA(0xc0).outImm(0xbf)
    .ldA(0x10).outImm(0xbe)
    .ldA(0x3f).outImm(0xbe)
    .ldA(0x36).outImm(0xbe)
    // Upload 64-tile planar 4bpp ASCII font into VRAM $0000 (2048 bytes)
    .ldA(0x00).outImm(0xbf).ldA(0x40).outImm(0xbf)
    .ldHL("vdp_font")
    .ldBC(2048)
    .label("ft_loop")
    .ldAFromHL().incHL().outImm(0xbe)
    .emit(0x0b) // DEC BC
    .ldAFromB().emit(0xb1) // OR C
    .jrNZ("ft_loop")
    // Draw UI lines to Name Table $3800 + row 2 ($3880)
    .ldA(0x80).outImm(0xbf).ldA(0x78).outImm(0xbf)
    .ldHL("ui_text")
    .label("tx_loop")
    .ldAFromHL().incHL()
    .orAA().jrZ("tx_done")
    .subA(0x20)
    .outImm(0xbe)
    .ldA(0x00).outImm(0xbe)
    .jr("tx_loop")
    .label("tx_done")
    // Turn on Display + VBlank IRQ ($E0 -> VDP Reg 1)
    .ldA(0xe0).outImm(0xbf).ldA(0x81).outImm(0xbf)
    .xorA().ldMemFromA(0xc000).ldMemFromA(0xc002).ldMemFromA(0xc003)
    .ldA(0x01).ldMemFromA(0xc001).ldMemFromA(0xc006)
    .ldA(0x0f).ldMemFromA(0xc004)
    .ldA(0x0c).ldMemFromA(0xc005)
    .call("load_pat")
    .ei()
    .jp("main_loop")

    // Subroutine load_pat: HL = pat_ptrs[order_tbl[order_idx]] (wraps at 0xFF forever!)
    .label("load_pat")
    .ldAFromMem(0xc000)
    .ldEFromA()
    .ldD(0x00)
    .ldHL("order_tbl")
    .addHLDE()
    .ldAFromHL()
    .cpA(0xff)
    .jrNZ("load_ok")
    .xorA()
    .ldMemFromA(0xc000)
    .ldHL("order_tbl")
    .ldAFromHL()
    .label("load_ok")
    .ldLFromA()
    .ldH(0x00)
    .addHLHL()                      // HL = patId * 2
    .ldDE("pat_ptrs")
    .addHLDE()
    .ldEFromHL()
    .incHL()
    .ldDFromHL()
    .exDEHL()                       // HL = address of pattern bytecode
    .ret()

    // Subroutine draw_sms_ui: patch VDP Name Table rows 4..7 ($3980, $39C0, $3A00, $3A40) with cursor & mute flags
    .label("draw_sms_ui")
    .pushHL()
    .pushBC()
    .pushDE()
    .ldC(0x00)
    .label("su_loop")
    // Cursor cell address = $3980 + row*64 (VDP write cmd hi = 0x79/0x7A)
    .ldAFromC().ldEFromA().ldD(0x00)
    .ldHL("sms_row_lo").addHLDE().ldAFromHL().outImm(0xbf)
    .ldHL("sms_row_hi").addHLDE().ldAFromHL().outImm(0xbf)
    .ldAFromMem(0xc003).cpA(0x00)
    .ldAFromMem(0xc003).emit(0xb9) // CP C
    .jrNZ("su_sp")
    .ldA(0x3e - 0x20).jr("su_cur") // '>'
    .label("su_sp").ldA(0x00) // ' '
    .label("su_cur").outImm(0xbe).xorA().outImm(0xbe)
    // Mute flag at col 7 (+14 bytes)
    .ldHL("sms_row_lo").addHLDE().ldAFromHL().addA(0x0e).outImm(0xbf)
    .ldHL("sms_row_hi").addHLDE().ldAFromHL().outImm(0xbf)
    .ldHL("sms_ch_bits").addHLDE().ldBFromHL()
    .ldAFromMem(0xc004).emit(0xa0) // AND B
    .jrZ("su_m")
    .ldA(0x4f - 0x20).jr("su_mw") // 'O'
    .label("su_m").ldA(0x2d - 0x20) // '-'
    .label("su_mw").outImm(0xbe).xorA().outImm(0xbe)
    .ldAFromC().incA().ldCFromA().cpA(0x04).jrNZ("su_loop")
    // Transpose readout char at $3A96
    .ldA(0x96).outImm(0xbf).ldA(0x7a).outImm(0xbf)
    .ldAFromMem(0xc005).ldEFromA().ldD(0x00)
    .ldHL("sms_tr_chars").addHLDE().ldAFromHL().subA(0x20).outImm(0xbe).xorA().outImm(0xbe)
    .popDE()
    .popBC()
    .popHL()
    .ret()

    // Main 60 Hz VBlank sequencer loop + Joypad Port $DC polling
    .label("main_loop")
    .halt()
    // Poll SMS Controller 1 (port $DC, active-low: 0=U, 1=D, 2=L, 3=R, 4=BTN1, 5=BTN2)
    .inImm(0xdc)
    .emit(0x2f) // CPL -> 1 = pressed
    .andA(0x3f)
    .ldBFromA()
    .ldAFromMem(0xc002)
    .emit(0x2f) // CPL old
    .emit(0xa0) // AND B -> rising edges
    .ldCFromA()
    .ldAFromB()
    .ldMemFromA(0xc002)
    // BTN1 (0x10): toggle Play/Pause (preserves existing BTN1 contract!)
    .ldAFromC()
    .andA(0x10)
    .jrZ("chk_b2")
    .ldAFromMem(0xc001)
    .emit(0xee, 0x01) // XOR 1
    .ldMemFromA(0xc001)
    .orAA()
    .jrNZ("chk_b2")
    .ldA(0x9f).outImm(0x7f)
    .ldA(0xbf).outImm(0x7f)
    .ldA(0xdf).outImm(0x7f)
    .ldA(0xff).outImm(0x7f)
    // BTN2 (0x20): toggle selected channel mute (cursor row 0..3)
    .label("chk_b2")
    .ldAFromC()
    .andA(0x20)
    .jrZ("chk_up")
    .ldAFromMem(0xc003).ldEFromA().ldD(0x00)
    .pushHL()
    .ldHL("sms_ch_bits").addHLDE().ldBFromHL()
    .ldAFromMem(0xc004).emit(0xa8).ldMemFromA(0xc004) // XOR B
    .emit(0xa0).jrNZ("b2_done") // still unmuted
    .ldHL("sms_mute_cmd").addHLDE().ldAFromHL().outImm(0x7f)
    .label("b2_done")
    .popHL()
    .ldA(0x01).ldMemFromA(0xc006)
    // Up (0x01): cursor -1 (wrap 0..3)
    .label("chk_up")
    .ldAFromC().andA(0x01).jrZ("chk_dn")
    .ldAFromMem(0xc003).decA().andA(0x03).ldMemFromA(0xc003)
    .ldA(0x01).ldMemFromA(0xc006)
    // Down (0x02): cursor +1 (wrap 0..3)
    .label("chk_dn")
    .ldAFromC().andA(0x02).jrZ("chk_l")
    .ldAFromMem(0xc003).incA().andA(0x03).ldMemFromA(0xc003)
    .ldA(0x01).ldMemFromA(0xc006)
    // Left (0x04): transpose -1
    .label("chk_l")
    .ldAFromC().andA(0x04).jrZ("chk_r")
    .ldAFromMem(0xc005).orAA().jrZ("chk_r").decA().ldMemFromA(0xc005)
    .ldA(0x01).ldMemFromA(0xc006)
    // Right (0x08): transpose +1
    .label("chk_r")
    .ldAFromC().andA(0x08).jrZ("chk_ui")
    .ldAFromMem(0xc005).cpA(24).jrZ("chk_ui").incA().ldMemFromA(0xc005)
    .ldA(0x01).ldMemFromA(0xc006)
    // Refresh VDP Name Table UI if dirty
    .label("chk_ui")
    .ldAFromMem(0xc006).orAA().jrZ("chk_play")
    .call("draw_sms_ui")
    .xorA().ldMemFromA(0xc006)
    .label("chk_play")
    .ldAFromMem(0xc001)
    .orAA()
    .jpZ("main_loop")
    .label("frame_entry")
    .ldAFromHL()
    .incHL()
    .cpA(0xfe)                      // 0xFE = Pattern RET -> next bar in order_tbl
    .jrZ("pat_ret")
    .cpA(0xfc)                      // 0xFC = YM2413 OPLL escape: <reg> <val> -> OUT ($F0), ($F1)
    .jrZ("do_opll")
    .orAA()                         // 0 PSG bytes this frame?
    .jpZ("main_loop")
    .ldBFromA()
    .label("psg_loop")
    .ldAFromHL()
    .incHL()
    // Apply per-channel mute mask on PSG volume latch bytes (0x90/0xB0/0xD0/0xF0)
    .ldCFromA()
    .andA(0x90).cpA(0x90).jrNZ("psg_chk_tone")
    .ldAFromC().rrca().rrca().rrca().rrca().rrca().andA(0x03)
    .ldEFromA().ldD(0x00)
    .pushHL().ldHL("sms_ch_bits").addHLDE().ldAFromMem(0xc004).emit(0xa6).popHL() // AND (HL)
    .jrNZ("psg_emit_c")
    .ldAFromC().orA(0x0f).outImm(0x7f).djnz("psg_loop").jp("main_loop")
    .label("psg_chk_tone")
    // Shift tone latch low nibble when transpose != 12
    .ldAFromC().andA(0x90).cpA(0x80).jrNZ("psg_emit_c")
    .ldAFromMem(0xc005).cpA(12).jrZ("psg_emit_c")
    .ldEFromA().ldD(0x00)
    .pushHL().ldHL("sms_tr_off").addHLDE().ldAFromC().emit(0x86).popHL() // ADD A,(HL)
    .andA(0x0f).ldEFromA().ldAFromC().andA(0xf0).emit(0xb3).outImm(0x7f) // OR E
    .djnz("psg_loop").jp("main_loop")
    .label("psg_emit_c")
    .ldAFromC()
    .outImm(0x7f)                   // SN76489 PSG hardware write!
    .djnz("psg_loop")
    .jp("main_loop")

    .label("do_opll")
    .ldAFromHL()
    .incHL()
    .outImm(0xf0)                   // YM2413 OPLL register select
    .ldAFromHL()
    .incHL()
    .outImm(0xf1)                   // YM2413 OPLL data write
    .jr("frame_entry")

    .label("pat_ret")
    .ldAFromMem(0xc000)
    .incA()
    .ldMemFromA(0xc000)
    .call("load_pat")
    .jr("frame_entry");

  const cleanTitle = String(title || "LSDJ-SMS").toUpperCase().replace(/[^A-Z0-9 #:/.-]/g, " ").slice(0, 22).padEnd(22, " ");
  const smsLines = [
    "LSDJ-SMS  SN76489+OPLL TRACKER  ",
    `SONG: ${cleanTitle}    `,
    "--------------------------------",
    "BTN1:PLAY B2:MUTE UD:CH LR:KEY  ",
    " SQ1  [O]  TONE 0  CH3-LINK     ",
    " SQ2  [O]  TONE 1  PSG          ",
    " SQ3  [O]  TONE 2  BASS         ",
    " NOI  [O]  LFSR    DRUMS        ",
    " KEY OFFSET: 0                  ",
  ];
  // Standard VDP Mode 4 register pairs (val, reg|0x80)
  asm.label("vdp_regs").data([
    0x04, 0x80, 0x80, 0x81, 0xff, 0x82, 0xff, 0x83, 0xff, 0x84, 0xff, 0x85,
    0xff, 0x86, 0x00, 0x87, 0x00, 0x88, 0x00, 0x89, 0xff, 0x8a,
  ]);
  asm.label("sms_ch_bits").data([0x01, 0x02, 0x04, 0x08]);
  asm.label("sms_mute_cmd").data([0x9f, 0xbf, 0xdf, 0xff]);
  asm.label("sms_row_lo").data([0x80, 0xc0, 0x00, 0x40]);
  asm.label("sms_row_hi").data([0x79, 0x79, 0x7a, 0x7a]);
  asm.label("sms_tr_off").data(Array.from({ length: 25 }, (_, i) => (12 - i) & 0xff));
  asm.label("sms_tr_chars").data(Array.from("ABCDEFGHIJKL0MNOPQRSTUVWX", (c) => c.charCodeAt(0)));
  asm.label("vdp_font").data(buildSmsVdpFont4bpp());
  asm.label("ui_text");
  for (const ln of smsLines) {
    for (let i = 0; i < 32; i++) asm.emit(ln.charCodeAt(i) & 0x7f);
  }
  asm.emit(0x00);

  const clampedOrder = order.slice(0, 254);
  asm.label("order_tbl").data(clampedOrder).emit(0xff);

  const maxDataEnd = 0x7ef0;
  const keptPats = [];
  let estPc = asm.pc() + barPatterns.length * 2 + 16;
  for (let i = 0; i < barPatterns.length; i++) {
    if (estPc + barPatterns[i].length >= maxDataEnd) break;
    keptPats.push(barPatterns[i]);
    estPc += barPatterns[i].length;
  }
  if (!keptPats.length) keptPats.push(new Uint8Array([0x00, 0xfe]));
  const orderPos = asm.labels.get("order_tbl");
  for (let i = 0; i < clampedOrder.length; i++) {
    if (clampedOrder[i] >= keptPats.length) clampedOrder[i] = clampedOrder[i] % keptPats.length;
    asm.bytes[orderPos + i] = clampedOrder[i];
  }

  asm.label("pat_ptrs");
  for (let i = 0; i < keptPats.length; i++) asm.word(`pat_${i}`);
  for (let i = 0; i < keptPats.length; i++) {
    asm.label(`pat_${i}`).data(keptPats[i]);
  }

  const { bytes: vmAndData } = asm.assemble();
  rom.set(vmAndData, 0x0000);

  // Standard Sega Master System "TMR SEGA" header at $7FF0..$7FFF
  const magic = "TMR SEGA";
  for (let i = 0; i < 8; i++) rom[0x7ff0 + i] = magic.charCodeAt(i);
  rom[0x7ff8] = 0x00; rom[0x7ff9] = 0x00;
  rom[0x7ffc] = 0x01; rom[0x7ffd] = 0x00; rom[0x7ffe] = 0x00;
  rom[0x7fff] = 0x4c; // Region Export (4) + Size 32 KiB (0xC)

  let sum = 0;
  for (let i = 0; i < 0x7ff0; i++) sum = (sum + rom[i]) & 0xffff;
  rom[0x7ffa] = sum & 0xff;
  rom[0x7ffb] = (sum >> 8) & 0xff;

  return {
    rom,
    bytecodeStats: {
      engine: "z80-bytecode-vm",
      orderLen: clampedOrder.length,
      uniquePatterns: keptPats.length,
      bytecodeBytes: vmAndData.length,
    },
  };
}

export function buildSmsJukeboxRom(psgStreamBytes) {
  const pat = new Uint8Array(psgStreamBytes.length);
  pat.set(psgStreamBytes);
  if (pat.length > 0 && pat[pat.length - 1] === 0xff) pat[pat.length - 1] = 0xfe;
  return buildSmsBytecodeRom([0], [pat]).rom;
}

export function createDefaultSmsInstruments() {
  return [
    { id: 0, name: "PSG LEAD", volTable: [14, 13, 12, 10, 9, 8] },
    { id: 1, name: "PSG ARP", volTable: [11, 10, 8, 7, 6], arpIntervals: [0, 4, 7], arpEnable: true },
    { id: 2, name: "CH3 PERIODIC BASS", periodicLink: true, volTable: [13, 12, 11, 9, 7] },
    { id: 3, name: "PSG DRUM", volTable: [14, 10, 5, 0] },
  ];
}

export function createDefaultSmsSong() {
  const sq1Bar = [67, 0, 71, 0, 74, 0, 72, 71, 67, 0, 65, 0, 67, 0, 74, 0];
  const sq2Bar = [55, 0, 0, 0, 59, 0, 0, 0, 60, 0, 0, 0, 62, 0, 0, 0];
  const sq3Bar = [43, 0, 43, 0, 46, 0, 43, 0, 48, 0, 48, 0, 50, 0, 43, 0];
  const noiBar = [0, 0, 60, 0, 48, 0, 60, 0, 0, 0, 60, 0, 48, 0, 60, 60];
  const mk = (arr, ins) => Array.from({ length: 64 }, (_, i) => ({ midi: arr[i % 16], ins, fxCmd: "", fxVal: 0, kill: false }));

  const song = createChipSong({
    sys: "sms",
    title: "PHANTASY PSG",
    bpm: 132,
    instruments: createDefaultSmsInstruments(),
    hwConfig: { ch3PeriodicBass: true, ym2413Enable: false },
    channels: [
      { id: "SQ1", role: "lead", steps: mk(sq1Bar, 0) },
      { id: "SQ2", role: "harmony", steps: mk(sq2Bar, 1) },
      { id: "SQ3", role: "bass", steps: mk(sq3Bar, 2) },
      { id: "NOI", role: "drums", steps: mk(noiBar, 3) },
    ],
  });
  return packFlatStepsToHierarchy(song);
}

export function arrangeRolesToSmsSong(roles) {
  const tp = normalizeTimbreProfile(roles.timbreProfile);
  const volFor = (style, hi) =>
    style === "pluck"
      ? [hi, Math.max(0, hi - 3), Math.max(0, hi - 6), Math.max(0, hi - 9), 0]
      : style === "sustain"
      ? [hi, Math.max(0, hi - 1), Math.max(0, hi - 1), Math.max(0, hi - 1)]
      : [hi, Math.max(0, hi - 1), Math.max(0, hi - 2), Math.max(0, hi - 4), Math.max(0, hi - 5)];

  const instruments = createDefaultSmsInstruments().map((ins) => ({ ...ins }));
  instruments[0].volTable = volFor(tp.lead.envStyle, 14);
  instruments[1].volTable = volFor(tp.harmony.envStyle, 11);
  instruments[1].arpEnable = Boolean(tp.harmony.isArp);
  instruments[2].volTable = volFor(tp.bass.envStyle, 13);

  const noiSteps = roles.drumHits.map((hit) => {
    if (hit?.kind === "kick") return { midi: 36, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "snare") return { midi: 48, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "metal") return { midi: 52, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "hat") return { midi: 60, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    return { midi: 0, ins: 3, fxCmd: "", fxVal: 0, kill: false };
  });

  const song = createChipSong({
    sys: "sms",
    title: roles.title,
    bpm: roles.bpm,
    instruments,
    hwConfig: { ch3PeriodicBass: true, ym2413Enable: false },
    channels: [
      { id: "SQ1", role: "lead", steps: roles.lead.map((e) => ({ ...e, ins: 0 })) },
      { id: "SQ2", role: "harmony", steps: roles.harmony.map((e) => ({ ...e, ins: 1 })) },
      { id: "SQ3", role: "bass", steps: roles.bass.map((e) => ({ ...e, ins: 2 })) },
      { id: "NOI", role: "drums", steps: noiSteps },
    ],
  });
  song.timbreProfile = tp;
  return packFlatStepsToHierarchy(song);
}

export function compileSmsChipSong(chipSong, rolesHint = null) {
  const flat = flattenChipSong(chipSong);
  const totalSteps = flat[0].steps.length;
  const groove = chipSong.grooves?.[0] || [6, 6];
  const baseFrames = Math.max(4, Math.round((60 * 60) / (chipSong.bpm * 4)));
  const insList = chipSong.instruments?.length >= 4 ? chipSong.instruments : createDefaultSmsInstruments();
  const hw = chipSong.hwConfig || {
    ch3PeriodicBass: true,
    ym2413Enable: false,
    opllPatch: 3,
    opllRhythm: true,
    opllCustomRegs: [0x21, 0x61, 0x1e, 0x07, 0xf3, 0xf2, 0x73, 0x62],
  };
  const grooves = Array.isArray(chipSong.grooves) && chipSong.grooves.length ? chipSong.grooves : [[6, 6]];
  const tables = Array.isArray(chipSong.tables) ? chipSong.tables : [];
  let activeGrooveIdx = 0;
  let activeOpllPatch = clamp(hw.opllPatch ?? 3, 0, 15);
  let activeCh3Link = hw.ch3PeriodicBass !== false;

  const vgmCmds = [];
  const barPatterns = [];
  const barKeyToId = new Map();
  const order = [];
  let barBuf = [];
  let frameOpll = [];
  let framePsgBytes = [];
  const psg = (val) => {
    const b = val & 0xff;
    vgmCmds.push(0x50, b);
    framePsgBytes.push(b);
  };
  const opll = (reg, val) => {
    if (hw.ym2413Enable) {
      vgmCmds.push(0x51, reg & 0xff, val & 0xff);
      frameOpll.push(reg & 0xff, val & 0xff);
    }
  };
  const flushRomFrame = () => {
    // Optional YM2413 OPLL commands (0xFC <reg> <val>) precede PSG byte count (0..250)
    for (let i = 0; i < frameOpll.length; i += 2) {
      barBuf.push(0xfc, frameOpll[i], frameOpll[i + 1]);
    }
    frameOpll = [];
    if (framePsgBytes.length === 0) {
      barBuf.push(0);
      return;
    }
    let off = 0;
    while (off < framePsgBytes.length) {
      const n = Math.min(250, framePsgBytes.length - off);
      barBuf.push(n);
      for (let i = 0; i < n; i++) barBuf.push(framePsgBytes[off + i]);
      off += n;
    }
    framePsgBytes = [];
  };
  const flushBar = () => {
    if (!barBuf.length) return;
    barBuf.push(0xfe); // Pattern RET opcode
    const pat = Uint8Array.from(barBuf);
    const key = Array.from(pat).join(",");
    let pid = barKeyToId.get(key);
    if (pid === undefined && barPatterns.length < 248) {
      pid = barPatterns.length;
      barKeyToId.set(key, pid);
      barPatterns.push(pat);
    }
    if (pid !== undefined) order.push(pid);
    barBuf = [];
  };

  psg(0x9f); psg(0xbf); psg(0xdf); psg(0xff);
  flushRomFrame();
  // Optional Japanese SMS YM2413 OPLL FM initialization (User Patch $00-$07 + Patches 1..15 + Rhythm Mode $0E)
  if (hw.ym2413Enable) {
    if (Array.isArray(hw.opllCustomRegs) && hw.opllCustomRegs.length >= 8) {
      for (let r = 0; r < 8; r++) opll(r, hw.opllCustomRegs[r] & 0xff);
    }
    opll(0x0e, hw.opllRhythm !== false ? 0x20 : 0x00); // Enable/disable 5-voice YM2413 hardware FM rhythm mode
    opll(0x30, (activeOpllPatch << 4) | 0x02); // Ch 0 Lead FM patch + vol
    opll(0x31, (15 << 4) | 0x03);              // Ch 1 Bass FM patch + vol
    opll(0x32, (10 << 4) | 0x04);              // Ch 2 Harmony FM patch + vol
    opll(0x36, 0x02); // Bass drum vol
    opll(0x37, 0x22); // Hi-hat / Snare vol
  }

  const sq1Steps = flat[0].steps;
  const sq2Steps = flat[1].steps;
  const sq3Steps = flat[2].steps;
  const noiSteps = flat[3].steps;

  let sq1Tick = 0, sq1Active = false;
  let sq2Tick = 0, sq2BaseMidi = 0, sq2Arp = null;
  let sq3BassMidi = 0, sq3Tick = 0;
  let drumTicks = 0, drumKind = null;
  let noiInPeriodic = false;
  let totalFrames = 0;

  for (let step = 0; step < totalSteps; step++) {
    if (step > 0 && step % 16 === 0) flushBar();
    for (let ch = 0; ch < 4; ch++) {
      const evG = flat[ch]?.steps?.[step];
      if (evG?.fxCmd === "G") activeGrooveIdx = clamp(evG.fxVal & 0x07, 0, grooves.length - 1);
    }
    const curGroove = grooves[activeGrooveIdx] || groove;
    const chord = rolesHint?.barChords?.[Math.floor(step / 16)] || { intervals: insList[1].arpIntervals || [0, 4, 7] };
    const drum = rolesHint?.drumHits?.[step] || (noiSteps[step]?.midi > 0 ? { kind: noiSteps[step].midi <= 50 ? "snare" : "hat" } : null);
    const swingRatio = (curGroove[step % curGroove.length] || 6) / 6;
    const stepFrames = Math.max(3, Math.round(baseFrames * swingRatio));

    for (let f = 0; f < stepFrames; f++) {
      if (f === 0) {
        const e0 = sq1Steps[step];
        if (e0.fxCmd === "M") {
          activeOpllPatch = clamp(e0.fxVal & 0x0f, 0, 15);
          opll(0x30, (activeOpllPatch << 4) | 0x02);
        }
        if (e0.fxCmd === "L") activeCh3Link = e0.fxVal > 0;
        if (e0.kill || e0.fxCmd === "K") { sq1Active = false; psg(0x9f); opll(0x20, 0x00); }
        else if (e0.midi > 0) {
          const pOff = e0.fxCmd === "P" ? (e0.fxVal > 127 ? e0.fxVal - 256 : e0.fxVal) : 0;
          const m = clamp(e0.midi + pOff, 45, 96);
          const hz = midiToHz(m);
          const div = clamp(Math.round(3579545 / (32 * hz)), 1, 1023);
          psg(0x80 | (div & 0x0f)); psg((div >> 4) & 0x3f);
          if (hw.ym2413Enable) {
            const oct = clamp(Math.floor((m - 12) / 12) - 1, 0, 7);
            const fnum = clamp(Math.round((hz * (1 << (18 - oct))) / 49716), 1, 511);
            opll(0x20, 0x00);
            opll(0x10, fnum & 0xff);
            opll(0x20, 0x10 | (oct << 1) | ((fnum >> 8) & 1)); // Key-on YM2413 Ch 0!
          }
          sq1Tick = 0; sq1Active = true;
        }

        const e1 = sq2Steps[step];
        if (e1.kill || e1.fxCmd === "K") { sq2BaseMidi = 0; sq2Arp = null; psg(0xbf); opll(0x22, 0x00); }
        else if (e1.midi > 0) {
          sq2BaseMidi = e1.midi;
          sq2Arp = e1.fxCmd === "C" && e1.fxVal > 0 ? [0, (e1.fxVal >> 4) & 0x0f, e1.fxVal & 0x0f] : null;
          sq2Tick = 0;
          if (hw.ym2413Enable) {
            const hz = midiToHz(clamp(e1.midi, 45, 96));
            const oct = clamp(Math.floor((e1.midi - 12) / 12) - 1, 0, 7);
            const fnum = clamp(Math.round((hz * (1 << (18 - oct))) / 49716), 1, 511);
            opll(0x22, 0x00);
            opll(0x12, fnum & 0xff);
            opll(0x22, 0x10 | (oct << 1) | ((fnum >> 8) & 1));
          }
        }

        const e2 = sq3Steps[step];
        const usePeriodicBass = activeCh3Link && insList[2]?.periodicLink !== false;
        if (e2.kill || e2.fxCmd === "K") { sq3BassMidi = 0; psg(0xdf); psg(0xff); opll(0x21, 0x00); }
        else if (e2.midi > 0) {
          sq3BassMidi = e2.midi; sq3Tick = 0;
          if (hw.ym2413Enable) {
            const hz = midiToHz(clamp(sq3BassMidi, 24, 60));
            const oct = clamp(Math.floor((sq3BassMidi - 12) / 12) - 1, 0, 7);
            const fnum = clamp(Math.round((hz * (1 << (18 - oct))) / 49716), 1, 511);
            opll(0x21, 0x00);
            opll(0x11, fnum & 0xff);
            opll(0x21, 0x10 | (oct << 1) | ((fnum >> 8) & 1));
          }
          if (usePeriodicBass) {
            const targetHz = midiToHz(clamp(sq3BassMidi, 24, 55));
            // Sega Master System VDP SN76489 uses a 16-bit periodic LFSR (shift_width = 16)
            const linkedDiv = clamp(Math.round(3579545 / (32 * targetHz * 16)), 1, 1023);
            psg(0xc0 | (linkedDiv & 0x0f)); psg((linkedDiv >> 4) & 0x3f);
            psg(0xdf); // Mute SQ3 tone so only deep CH3-linked periodic bass sounds on NOI
          } else {
            const div = clamp(Math.round(3579545 / (32 * midiToHz(Math.max(45, sq3BassMidi)))), 1, 1023);
            psg(0xc0 | (div & 0x0f)); psg((div >> 4) & 0x3f);
            psg(0xd0 | (15 - 12));
          }
        }

        if (drum) {
          drumKind = drum.kind;
          drumTicks = drum.kind === "snare" ? 3 : 2;
          psg(drum.kind === "snare" ? 0xe5 : 0xe4);
          if (hw.ym2413Enable && hw.opllRhythm !== false) opll(0x0e, drum.kind === "snare" ? 0x28 : 0x31);
          noiInPeriodic = false;
        }
      }

      if (sq1Active) {
        const vTbl = insList[0].volTable || [14, 13, 11, 9, 8, 7];
        const v = vTbl[Math.min(sq1Tick, vTbl.length - 1)] || 0;
        psg(v <= 0 ? 0x9f : (0x90 | (15 - clamp(v, 0, 15))));
        sq1Tick++;
      }

      if (sq2BaseMidi > 0) {
        const doSq2Arp = Boolean(sq2Arp) || insList[1].arpEnable === true;
        const intervals = sq2Arp || chord.intervals;
        const arpMidi = sq2BaseMidi + (doSq2Arp ? (intervals[Math.floor(sq2Tick / 2) % intervals.length] || 0) : 0);
        const div = clamp(Math.round(3579545 / (32 * midiToHz(Math.max(45, arpMidi)))), 1, 1023);
        psg(0xa0 | (div & 0x0f)); psg((div >> 4) & 0x3f);
        const vTbl = insList[1].volTable || [11, 10, 8, 7, 6];
        const v = vTbl[Math.min(sq2Tick, vTbl.length - 1)] || 0;
        psg(v <= 0 ? 0xbf : (0xb0 | (15 - clamp(v, 0, 15))));
        sq2Tick++;
      }

      if (drumTicks > 0) {
        const dVol = drumKind === "snare" ? [14, 10, 5][3 - drumTicks] : [11, 5][2 - drumTicks];
        psg(0xf0 | (15 - (dVol || 0)));
        drumTicks--;
      } else if (hw.ch3PeriodicBass !== false && insList[2]?.periodicLink !== false && sq3BassMidi > 0) {
        if (!noiInPeriodic) { psg(0xe3); noiInPeriodic = true; }
        const vTbl = insList[2].volTable || [13, 12, 11, 9, 8];
        const v = vTbl[Math.min(sq3Tick, vTbl.length - 1)] || 0;
        psg(v <= 0 ? 0xff : (0xf0 | (15 - clamp(v, 0, 15))));
        sq3Tick++;
      } else {
        psg(0xff);
      }

      vgmCmds.push(0x62);
      flushRomFrame();
      totalFrames++;
    }
  }

  psg(0x9f); psg(0xbf); psg(0xdf); psg(0xff);
  flushRomFrame();
  flushBar();
  vgmCmds.push(0x66);
  if (!barPatterns.length) {
    barPatterns.push(new Uint8Array([0x00, 0xfe]));
    order.push(0);
  }

  const vgm = buildSmsVgm(new Uint8Array(vgmCmds), totalFrames * 735, { ym2413: Boolean(hw.ym2413Enable) });
  const { rom, bytecodeStats } = buildSmsBytecodeRom(order, barPatterns, chipSong.title);
  return { vgm, rom, bytecodeStats, chipSong };
}

export function buildNativeSmsFromDecodedLsdj(source, opts = {}) {
  const roles = extractMusicalRoles(source);
  if (opts.title) roles.title = opts.title;
  const chipSong = arrangeRolesToSmsSong(roles);
  return compileSmsChipSong(chipSong, roles);
}
