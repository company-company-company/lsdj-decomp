// Native 10-Channel LSDj-MD Engine (src/chips/lsdj-genesis.js)
// Built from scratch for Sega Genesis / Mega Drive YM2612 (6 FM / DAC) + SN76489 (4 PSG):
//   - FM1: Bright 4-op FM Lead with 60 Hz Table TL-modulation (evolving brightness!)
//   - FM2: Warm Detuned FM Harmony / Brass Stab
//   - FM3: Punchy YM2612 Slap / Sub FM Bass (Koshiro / Streets of Rage 2 style)
//   - FM4: FM Chord Pad with Hardware LFO Vibrato
//   - FM5: Metallic FM Rim / Bell Percussion Accent
//   - FM6: 8-bit PCM DAC Kick & Snare Drum Channel (YM2612 $2B DAC enable + $2A PCM stream)
//   - PSG1..3: Crisp 8-bit SN76489 Chord Arpeggios & Sparkle Counter-Lines
//   - PSG-N: Crisp White-Noise Hi-Hats & Shakers

import { buildGenesisJukeboxRom } from "../gen-rom.js";
import { Asm68k } from "./asm-cpu.js";
import { buildGenesisVdpFont4bpp } from "./rom-font.js";
import {
  createChipSong,
  extractMusicalRoles,
  flattenChipSong,
  packFlatStepsToHierarchy,
  normalizeTimbreProfile,
  midiToHz,
  clamp,
} from "./tracker-core.js";

function writeU32LE(arr, off, val) {
  arr[off] = val & 0xff;
  arr[off + 1] = (val >>> 8) & 0xff;
  arr[off + 2] = (val >>> 16) & 0xff;
  arr[off + 3] = (val >>> 24) & 0xff;
}

function buildVgmFile(cmdBytes, totalSamples) {
  const headerLen = 0x40;
  const totalLen = headerLen + cmdBytes.length;
  const out = new Uint8Array(totalLen);
  out[0] = 0x56; out[1] = 0x67; out[2] = 0x6d; out[3] = 0x20;
  writeU32LE(out, 0x04, totalLen - 4);
  writeU32LE(out, 0x08, 0x00000150);
  writeU32LE(out, 0x0c, 3579545);
  writeU32LE(out, 0x18, totalSamples);
  writeU32LE(out, 0x24, 60);
  writeU32LE(out, 0x2c, 7670454);
  writeU32LE(out, 0x34, headerLen - 0x34);
  out.set(cmdBytes, headerLen);
  return out;
}

function ymFnumBlock(hz) {
  let block = 4;
  let fnum = Math.round((hz * (1 << (21 - block))) / 53267);
  while (fnum > 2047 && block < 7) { block++; fnum = Math.round((hz * (1 << (21 - block))) / 53267); }
  while (fnum < 512 && block > 0) { block--; fnum = Math.round((hz * (1 << (21 - block))) / 53267); }
  return { block: clamp(block, 0, 7), fnum: clamp(fnum, 1, 2047) };
}

export const GENESIS_FM_PRESETS = [
  { name: "FM LEAD", algo: 4, fb: 5, pan: 0xc0, ams: 0, fms: 2, mul: [1, 2, 1, 3], dt: [3, 0, 5, 1], tl: [24, 20, 8, 8], rs: [1, 1, 0, 1], ar: [31, 31, 31, 31], dr: [8, 10, 6, 7], sr: [2, 2, 1, 2], sl: [2, 3, 2, 2], rr: [6, 6, 6, 6], ssg: [0, 0, 0, 0], modOp: 0, tlTable: [20, 22, 25, 28, 30] },
  { name: "FM BRASS", algo: 2, fb: 4, pan: 0xc0, ams: 0, fms: 1, mul: [1, 1, 2, 1], dt: [2, 5, 0, 1], tl: [32, 28, 24, 12], rs: [0, 0, 1, 1], ar: [27, 27, 28, 30], dr: [6, 6, 6, 7], sr: [2, 2, 2, 2], sl: [2, 2, 2, 2], rr: [5, 5, 5, 5], ssg: [0, 0, 0, 0], modOp: 0, tlTable: [27, 30, 32, 34] },
  { name: "SLAP BASS", algo: 0, fb: 6, pan: 0xc0, ams: 0, fms: 0, mul: [2, 1, 1, 1], dt: [0, 3, 0, 1], tl: [22, 26, 18, 5], rs: [2, 1, 1, 0], ar: [31, 31, 31, 31], dr: [14, 11, 9, 6], sr: [3, 2, 2, 1], sl: [3, 2, 2, 2], rr: [8, 8, 8, 8], ssg: [0, 0, 0, 0], modOp: 2, tlTable: [14, 18, 22, 26] },
  { name: "FM PAD", algo: 5, fb: 3, pan: 0xc0, ams: 1, fms: 3, mul: [1, 1, 1, 2], dt: [3, 7, 1, 5], tl: [36, 22, 22, 24], rs: [0, 0, 0, 0], ar: [20, 20, 20, 20], dr: [4, 4, 4, 4], sr: [1, 1, 1, 1], sl: [2, 2, 2, 2], rr: [4, 4, 4, 4], ssg: [0, 0, 0, 0], modOp: 0, tlTable: [36] },
  { name: "FM BELL", algo: 7, fb: 7, pan: 0xc0, ams: 0, fms: 1, mul: [7, 11, 3, 1], dt: [1, 6, 2, 0], tl: [26, 28, 24, 20], rs: [2, 2, 1, 1], ar: [31, 31, 31, 31], dr: [18, 20, 16, 14], sr: [4, 4, 3, 2], sl: [4, 4, 3, 3], rr: [8, 8, 8, 8], ssg: [0, 0, 0, 0], modOp: 0, tlTable: [26] },
  { name: "E-PIANO", algo: 4, fb: 2, pan: 0xc0, ams: 0, fms: 2, mul: [14, 1, 1, 1], dt: [0, 0, 3, 5], tl: [44, 14, 34, 12], rs: [2, 1, 2, 1], ar: [31, 31, 31, 31], dr: [14, 8, 12, 7], sr: [3, 2, 2, 2], sl: [3, 3, 2, 2], rr: [7, 6, 7, 6], ssg: [0, 0, 0, 0], modOp: 0, tlTable: [44, 46, 50] },
  { name: "ORGAN", algo: 7, fb: 3, pan: 0xc0, ams: 0, fms: 1, mul: [1, 2, 4, 6], dt: [0, 1, 5, 2], tl: [16, 20, 26, 30], rs: [0, 0, 0, 0], ar: [31, 31, 31, 31], dr: [0, 0, 0, 0], sr: [0, 0, 0, 0], sl: [0, 0, 0, 0], rr: [10, 10, 10, 10], ssg: [0, 0, 0, 0], modOp: 0, tlTable: [16] },
  { name: "ACID LEAD", algo: 1, fb: 7, pan: 0xc0, ams: 0, fms: 2, mul: [1, 2, 1, 1], dt: [1, 5, 2, 0], tl: [18, 22, 16, 6], rs: [1, 1, 1, 0], ar: [31, 31, 31, 31], dr: [12, 11, 10, 7], sr: [2, 2, 2, 1], sl: [2, 2, 2, 2], rr: [7, 7, 7, 6], ssg: [8, 0, 0, 0], modOp: 0, tlTable: [10, 14, 20, 26, 32] },
];

export function createDefaultGenesisInstruments() {
  return GENESIS_FM_PRESETS.slice(0, 5).map((p, id) => ({ id, ...p, mul: [...p.mul], dt: [...p.dt], tl: [...p.tl], rs: [...p.rs], ar: [...p.ar], dr: [...p.dr], sr: [...p.sr], sl: [...p.sl], rr: [...p.rr], ssg: [...p.ssg], tlTable: [...p.tlTable] }));
}

export function createDefaultGenesisSong() {
  const fm1Bar = [65, 0, 68, 0, 72, 0, 70, 68, 65, 0, 63, 0, 65, 0, 72, 0];
  const fm2Bar = [53, 0, 0, 0, 56, 0, 0, 0, 58, 0, 0, 0, 60, 0, 0, 0];
  const fm3Bar = [41, 0, 41, 53, 0, 41, 48, 0, 39, 0, 39, 51, 41, 0, 48, 0];
  const fm4Bar = [60, 0, 0, 0, 0, 0, 0, 0, 58, 0, 0, 0, 0, 0, 0, 0];
  const fm5Bar = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 0, 0, 0];
  const dacBar = [36, 0, 0, 0, 40, 0, 0, 0, 36, 0, 36, 0, 40, 0, 0, 0];
  const ps1Bar = [77, 0, 0, 0, 80, 0, 0, 0, 84, 0, 0, 0, 80, 0, 0, 0];
  const ps2Bar = [0, 0, 80, 0, 0, 0, 84, 0, 0, 0, 87, 0, 0, 0, 84, 0];
  const ps3Bar = new Array(16).fill(0);
  const psnBar = [0, 0, 60, 0, 0, 0, 60, 0, 0, 0, 60, 0, 0, 0, 60, 60];

  const mk = (arr, ins) => Array.from({ length: 64 }, (_, i) => ({ midi: arr[i % 16], ins, fxCmd: "", fxVal: 0, kill: false }));

  const song = createChipSong({
    sys: "gen",
    title: "YM2612 CLUB",
    bpm: 128,
    instruments: createDefaultGenesisInstruments(),
    hwConfig: { lfoEnable: true, lfoRate: 3, dacEnable: true },
    channels: [
      { id: "FM1", role: "lead", steps: mk(fm1Bar, 0) },
      { id: "FM2", role: "harmony", steps: mk(fm2Bar, 1) },
      { id: "FM3", role: "bass", steps: mk(fm3Bar, 2) },
      { id: "FM4", role: "pad", steps: mk(fm4Bar, 3) },
      { id: "FM5", role: "accent", steps: mk(fm5Bar, 4) },
      { id: "FM6", role: "dac", steps: mk(dacBar, 0) },
      { id: "PSG1", role: "arp1", steps: mk(ps1Bar, 0) },
      { id: "PSG2", role: "arp2", steps: mk(ps2Bar, 0) },
      { id: "PSG3", role: "arp3", steps: mk(ps3Bar, 0) },
      { id: "PSGN", role: "hats", steps: mk(psnBar, 0) },
    ],
  });
  return packFlatStepsToHierarchy(song);
}

function buildMatchedFmPatch(id, role, envStyle, duty, waveStyle) {
  const drLead = envStyle === "pluck" ? 15 : envStyle === "sustain" ? 2 : 7;
  const slLead = envStyle === "pluck" ? 5 : envStyle === "sustain" ? 0 : 2;
  const rrLead = envStyle === "pluck" ? 9 : envStyle === "sustain" ? 4 : 6;
  if (role === "bass") {
    if (waveStyle === "acid" || envStyle === "pluck") {
      return {
        id, name: "SLAP BASS", algo: 0, fb: 6, pan: 0xc0, ams: 0, fms: 0,
        mul: [2, 1, 1, 1], dt: [0, 3, 0, 1], tl: [22, 26, 18, 5],
        rs: [2, 1, 1, 0], ar: [31, 31, 31, 31],
        dr: [14, 11, 9, envStyle === "pluck" ? 14 : 6], sr: [3, 2, 2, 1],
        sl: [3, 2, 2, envStyle === "pluck" ? 4 : 2], rr: [8, 8, 8, 8],
        ssg: [0, 0, 0, 0], modOp: 2, tlTable: [14, 18, 22, 26],
      };
    }
    // Warm sustained FM sub/triangle bass matching GB WAV / NES TRI / SID Tri
    return {
      id, name: "SUB BASS", algo: 4, fb: 3, pan: 0xc0, ams: 0, fms: 0,
      mul: [1, 1, 1, 1], dt: [0, 0, 0, 0], tl: [38, 12, 42, 10],
      rs: [0, 0, 0, 0], ar: [31, 31, 31, 31],
      dr: [4, 2, 4, 2], sr: [1, 0, 1, 0],
      sl: [1, 0, 1, 0], rr: [6, 6, 6, 6],
      ssg: [0, 0, 0, 0], modOp: 0, tlTable: [38],
    };
  }
  // Square/hollow pulse-equivalent FM lead/harmony matched to duty cycle & envelope
  const modTl = duty === 0 ? 18 : duty === 1 ? 22 : duty === 2 ? 28 : 24;
  const modMul = duty === 2 ? 2 : 3;
  const baseVol = role === "harmony" ? 14 : 8;
  return {
    id,
    name: role === "harmony" ? "FM HARM" : "FM LEAD",
    algo: 4,
    fb: duty === 0 ? 5 : 4,
    pan: 0xc0,
    ams: 0,
    fms: 1,
    mul: [modMul, 1, 1, 1],
    dt: [0, 0, 1, 0],
    tl: [modTl, baseVol, modTl + 6, baseVol],
    rs: [1, 1, 0, 1],
    ar: [31, 31, 31, 31],
    dr: [drLead + 2, drLead, drLead + 2, drLead],
    sr: [envStyle === "sustain" ? 0 : 2, envStyle === "sustain" ? 0 : 2, 1, envStyle === "sustain" ? 0 : 2],
    sl: [slLead, slLead, slLead, slLead],
    rr: [rrLead, rrLead, rrLead, rrLead],
    ssg: [0, 0, 0, 0],
    modOp: 0,
    tlTable: [modTl],
  };
}

export function arrangeRolesToGenesisSong(roles) {
  const tp = normalizeTimbreProfile(roles.timbreProfile);
  const totalSteps = roles.totalSteps;
  const emptySteps = (ins = 0) => Array.from({ length: totalSteps }, () => ({ midi: 0, ins, fxCmd: "", fxVal: 0, kill: false }));

  const dacSteps = roles.drumHits.map((hit) => {
    if (hit?.kind === "kick") return { midi: 36, ins: 0, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "snare") return { midi: 40, ins: 1, fxCmd: "", fxVal: 0, kill: false };
    return { midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false };
  });
  const psgNSteps = roles.drumHits.map((hit) =>
    hit?.kind === "hat" || hit?.kind === "metal"
      ? { midi: 60, ins: 0, fxCmd: "", fxVal: 0, kill: false }
      : { midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false },
  );

  const instruments = createDefaultGenesisInstruments();
  instruments[0] = buildMatchedFmPatch(0, "lead", tp.lead.envStyle, tp.lead.duty, tp.lead.waveStyle);
  instruments[1] = buildMatchedFmPatch(1, "harmony", tp.harmony.envStyle, tp.harmony.duty, tp.harmony.waveStyle);
  instruments[2] = buildMatchedFmPatch(2, "bass", tp.bass.envStyle, 2, tp.bass.waveStyle);

  const song = createChipSong({
    sys: "gen",
    title: roles.title,
    bpm: roles.bpm,
    instruments,
    hwConfig: { lfoEnable: true, lfoRate: 3, dacEnable: true },
    channels: [
      { id: "FM1", role: "lead", steps: roles.lead.map((e) => ({ ...e, ins: 0 })) },
      { id: "FM2", role: "harmony", steps: roles.harmony.map((e) => ({ ...e, ins: 1 })) },
      { id: "FM3", role: "bass", steps: roles.bass.map((e) => ({ ...e, ins: 2 })) },
      { id: "FM4", role: "pad", steps: emptySteps(3) },
      { id: "FM5", role: "accent", steps: emptySteps(4) },
      { id: "FM6", role: "dac", steps: dacSteps },
      { id: "PSG1", role: "arp1", steps: emptySteps(0) },
      { id: "PSG2", role: "arp2", steps: emptySteps(0) },
      { id: "PSG3", role: "arp3", steps: emptySteps(0) },
      { id: "PSGN", role: "hats", steps: psgNSteps },
    ],
  });
  song.timbreProfile = tp;
  return packFlatStepsToHierarchy(song);
}

// Synthesize real 8-bit unsigned PCM drum samples (Kick + Snare) for YM2612 FM6 DAC Data Block (VGM 0x67).
// Streamed at 44100 / 12 = 3675 Hz (61 samples/frame * 3 frames = 183 samples = ~50 ms punch).
function buildGenesisDacBank(dacKit = null) {
  const dacRate = 3675;
  const kickLen = 183;
  const snareLen = 183;
  const bank = new Uint8Array(kickLen + snareLen);
  const preset = dacKit?.preset || "PUNCH";
  const kickHz = clamp(Number(dacKit?.kickPitch) || (preset === "808" ? 135 : preset === "CRUNCH" ? 210 : 180), 80, 280);
  const kickDec = clamp(Number(dacKit?.kickDecay) || (preset === "808" ? 0.9 : 1.4), 0.6, 2.5);
  const snareGr = clamp(Number(dacKit?.snareNoise) || (preset === "CRUNCH" ? 0.9 : 0.7), 0.2, 1.0);
  // 8-bit PCM Kick (fast pitch drop sine)
  let phase = 0;
  for (let i = 0; i < kickLen; i++) {
    const t = i / kickLen;
    const freq = kickHz * Math.pow(0.22, t);
    phase += (2 * Math.PI * freq) / dacRate;
    const env = Math.pow(1 - t, kickDec);
    let sample = Math.sin(phase) * env;
    if (preset === "CRUNCH") sample = Math.round(sample * 6) / 6;
    bank[i] = clamp(Math.round(128 + sample * 116), 0, 255);
  }
  // 8-bit PCM Snare (body + crisp LFSR noise burst)
  let lfsr = 0x5a3c;
  for (let i = 0; i < snareLen; i++) {
    const t = i / snareLen;
    const bit = ((lfsr >> 0) ^ (lfsr >> 2) ^ (lfsr >> 3) ^ (lfsr >> 5)) & 1;
    lfsr = (lfsr >> 1) | (bit << 15);
    const noise = (lfsr & 1) ? 1 : -1;
    const body = Math.sin((2 * Math.PI * 190 * i) / dacRate) * Math.pow(1 - t, 3);
    const env = Math.pow(1 - t, 1.6);
    bank[kickLen + i] = clamp(Math.round(128 + (noise * snareGr + body * 0.5) * 112 * env), 0, 255);
  }
  return { bank, kickOff: 0, kickLen, snareOff: kickLen, snareLen };
}

/**
 * Build a genuine 128 KiB Motorola 68000 Sega Genesis / Mega Drive (.md) cartridge
 * with a native 68000 Pattern-Call Bytecode Sequencer VM (Order Table -> Deduplicated Bar Patterns -> RET -> Loop).
 * Unlocks TMSS, requests Z80 bus, writes YM2612 Port 0/1 ($A04000-$A04003) with hardware busy-wait,
 * SN76489 PSG ($C00011), and streams embedded 8-bit PCM DAC drums at 60 Hz VBlank ($C00004 bit 3).
 */
export function buildGenesisBytecodeRom(title, order, barPatterns, dacBank) {
  const ROM_SIZE = 131072; // 128 KiB Mega Drive cartridge
  const rom = new Uint8Array(ROM_SIZE);
  const putU16BE = (off, v) => { rom[off] = (v >> 8) & 0xff; rom[off + 1] = v & 0xff; };
  const putU32BE = (off, v) => { rom[off] = (v >>> 24) & 0xff; rom[off + 1] = (v >>> 16) & 0xff; rom[off + 2] = (v >>> 8) & 0xff; rom[off + 3] = v & 0xff; };
  const putAscii = (off, s, len) => {
    for (let i = 0; i < len; i++) rom[off + i] = i < s.length ? (s.charCodeAt(i) & 0x7f) : 0x20;
  };

  // 68000 Vector table ($000000-$0000FF): SP = $00FFFE00, Reset PC = $000200
  putU32BE(0x00, 0x00fffe00);
  putU32BE(0x04, 0x00000200);
  for (let v = 2; v < 64; v++) putU32BE(v * 4, 0x00000200);

  // Standard Sega Mega Drive Header ($000100-$0001FF)
  putAscii(0x100, "SEGA MEGA DRIVE ", 16);
  putAscii(0x110, "(C)CHIP 2026.DEC", 16);
  putAscii(0x120, String(title || "LSDJ-MD 68K-VM").toUpperCase(), 48);
  putAscii(0x150, String(title || "LSDJ-MD 68K-VM").toUpperCase(), 48);
  putAscii(0x180, "GM LSDJMD01-00", 14);
  putAscii(0x190, "J               ", 16);
  putU32BE(0x1a0, 0x00000000);
  putU32BE(0x1a4, ROM_SIZE - 1);
  putU32BE(0x1a8, 0x00ff0000);
  putU32BE(0x1ac, 0x00ffffff);
  putAscii(0x1f0, "JUE             ", 16);

  // Assemble genuine 68000 Pattern-Call Bytecode Sequencer VM at $000200
  const asm = new Asm68k(0x000200);
  asm
    .label("start")
    .moveSrImm(0x2700) // Supervisor mode, mask interrupts
    // TMSS unlock: if ($A10001 & 0x0F) != 0, write 'SEGA' to $A14000
    .moveBAbsLToDn(0x00a10001, 0)
    .andImmWDn(0x000f, 0)
    .beq("skip_tmss")
    .moveImmLToAbsL(0x53454741, 0x00a14000)
    .label("skip_tmss")
    // Request Z80 bus & release Z80 reset so 68000 owns YM2612 cleanly
    .moveImmWToAbsL(0x0100, 0x00a11100)
    .moveImmWToAbsL(0x0100, 0x00a11200)
    // Load hardware base registers: a1 = $A04000 (YM2612), a2 = $C00011 (PSG), a3 = $C00004 (VDP ctrl)
    .leaAbsL(0x00a04000, 1)
    .leaAbsL(0x00c00011, 2)
    .leaAbsL(0x00c00004, 3)
    .leaAbsL(0x00c00000, 6) // a6 = VDP data port
    // Configure Joypad 1 TH direction ($A10009 = $40)
    .moveImmBToAbsL(0x40, 0x00a10009)
    // Initialize VDP registers for H40 320x224 Plane A at $C000
    .leaAbsL("vdp_regs", 4)
    .moveImmWToDn(18, 2)
    .label("vdp_init_loop")
    .moveWPostIncToDn(4, 0)
    .w16(0x3680) // MOVE.W d0, (a3)
    .dbra(2, "vdp_init_loop")
    // Load CRAM palette (color 0=dark obsidian, 1=bright white, 2=cyan accent)
    .moveImmLToAbsL(0xc0000000, 0x00c00004)
    .moveImmWToAbsL(0x0200, 0x00c00000)
    .moveImmWToAbsL(0x0eee, 0x00c00000)
    .moveImmWToAbsL(0x0ec4, 0x00c00000)
    .moveImmWToAbsL(0x026a, 0x00c00000)
    // Load 64-tile 4bpp ASCII font into VRAM $0020 (tile index 1..64)
    .moveImmLToAbsL(0x40200000, 0x00c00004)
    .leaAbsL("vdp_font", 4)
    .moveImmWToDn(511, 2) // 2048 bytes / 4 = 512 longs
    .label("font_loop")
    .w16(0x2c9c) // MOVE.L (a4)+, (a6)
    .dbra(2, "font_loop")
    // Draw Plane A tracker UI text starting at VRAM $C104 (row 2, col 2; 64-tile Plane A width)
    .leaAbsL("ui_text", 4)
    .moveImmLToAbsL(0x41040003, 0x00c00004) // VRAM write $C104
    .label("txt_row")
    .moveImmWToDn(31, 2)
    .label("txt_col")
    .moveq(0, 0)
    .moveBPostIncToDn(4, 0)
    .beq("txt_done")
    .addImmWDn(1 - 0x20, 0) // ASCII 0x20 -> tile 1
    .w16(0x3c80) // MOVE.W d0, (a6)
    .dbra(2, "txt_col")
    .moveImmWToDn(31, 2) // Pad remaining 32 Plane A columns with blank tile 1 (space)
    .moveImmWToDn(1, 0)
    .label("txt_pad")
    .w16(0x3c80)
    .dbra(2, "txt_pad")
    .bra("txt_row")
    .label("txt_done")
    .moveq(0, 5) // d5 = order_idx
    .moveq(1, 6) // d6 = playing (1=on, 0=paused)
    .moveq(0, 7) // d7 = prev TH=0 joy state
    // Work RAM editor state: $FF0000=cursor(0..5), $FF0001=mute_mask($3F), $FF0002=tl_offset(0..31), $FF0003=prev_hi
    .moveImmBToAbsL(0x00, 0x00ff0000)
    .moveImmBToAbsL(0x3f, 0x00ff0001)
    .moveImmBToAbsL(0x10, 0x00ff0002)
    .moveImmBToAbsL(0x00, 0x00ff0003)
    .bsr("load_pat")

    // Main bytecode interpreter loop
    .label("vm_loop")
    .moveq(0, 0)
    .moveBPostIncToDn(0, 0) // d0 = opcode from (a0)+
    .cmpImmBDn(0x01, 0)
    .beq("op_ym0")
    .cmpImmBDn(0x02, 0)
    .beq("op_ym1")
    .cmpImmBDn(0x03, 0)
    .beq("op_psg")
    .cmpImmBDn(0x04, 0)
    .beq("op_dac")
    .cmpImmBDn(0xfd, 0)
    .beq("op_vblank")
    .cmpImmBDn(0xfe, 0)
    .beq("op_pat_ret")
    .bra("vm_loop")

    // Opcode 0x01: YM2612 Port 0 (<reg>, <val>) with hardware busy wait
    .label("op_ym0")
    .bsr("ym_wait")
    .moveBPostIncToDn(0, 1)
    .moveBDnToInd(1, 1) // ($A04000) = reg
    .bsr("ym_wait")
    .moveBPostIncToDn(0, 1)
    .moveBDnToDisp(1, 1, 1) // ($A04001) = val
    .bra("vm_loop")

    // Opcode 0x02: YM2612 Port 1 (<reg>, <val>)
    .label("op_ym1")
    .bsr("ym_wait")
    .moveBPostIncToDn(0, 1)
    .moveBDnToDisp(1, 1, 2) // ($A04002) = reg
    .bsr("ym_wait")
    .moveBPostIncToDn(0, 1)
    .moveBDnToDisp(1, 1, 3) // ($A04003) = val
    .bra("vm_loop")

    // Opcode 0x03: SN76489 PSG (<byte>) -> ($C00011)
    .label("op_psg")
    .moveBPostIncToDn(0, 1)
    .moveBDnToInd(1, 2)
    .bra("vm_loop")

    // Opcode 0x04: 8-bit PCM DAC drum burst (<kind>: 0=kick, 1=snare) -> YM2612 $2A
    .label("op_dac")
    .moveBPostIncToDn(0, 1)
    .tstBDn(1)
    .bne("dac_snare")
    .leaAbsL("dac_kick", 4)
    .bra("dac_go")
    .label("dac_snare")
    .leaAbsL("dac_snare_data", 4)
    .label("dac_go")
    .moveImmWToDn(60, 2) // Stream 61 PCM samples for this frame
    .label("dac_loop")
    .bsr("ym_wait")
    .moveBImmToInd(0x2a, 1)
    .bsr("ym_wait")
    .moveBPostIncToDn(4, 1)
    .moveBDnToDisp(1, 1, 1)
    .dbra(2, "dac_loop")
    .bra("vm_loop")

    // Opcode 0xFD: Wait for next 60 Hz VDP VBlank ($C00004 bit 3) + poll Genesis Pad 1 ($A10003)
    .label("op_vblank")
    .label("vb_wait0")
    .moveWIndToDn(3, 1)
    .btstImmDn(3, 1)
    .bne("vb_wait0")
    .label("vb_wait1")
    .moveWIndToDn(3, 1)
    .btstImmDn(3, 1)
    .beq("vb_wait1")
    // Poll Controller 1 ($A10003): TH=0 reads Start (bit 5) & A (bit 4) active-low
    .moveImmBToAbsL(0x00, 0x00a10003)
    .nop().nop()
    .moveBAbsLToDn(0x00a10003, 1)
    .moveImmBToAbsL(0x40, 0x00a10003)
    .andImmWDn(0x0030, 1) // active-low bits 4(A), 5(Start)
    .w16(0x0a41).w16(0x0030) // EORI.W #$30, d1 -> 1 = pressed
    // Rising edge: if Start pressed, restart song; if A pressed, toggle play/pause
    .moveDnToDnW(1, 2)
    .w16(0x4647) // NOT.W d7
    .w16(0xc447) // AND.W d7, d2 (pressed edges)
    .w16(0x4647) // restore d7
    .moveDnToDnW(1, 7)
    .btstImmDn(5, 2)
    .beq("chk_pad_a")
    .moveq(0, 5)
    .bsr("load_pat")
    .label("chk_pad_a")
    .btstImmDn(4, 2)
    .beq("poll_pad_hi")
    .w16(0x0a46).w16(0x0001) // EORI.W #1, d6
    .bne("poll_pad_hi")
    // Silence SN76489 PSG immediately when paused
    .moveBImmToInd(0x9f, 2)
    .moveBImmToInd(0xbf, 2)
    .moveBImmToInd(0xdf, 2)
    .moveBImmToInd(0xff, 2)
    // Poll TH=1 ($A10003): bits 0=Up, 1=Down, 2=Left, 3=Right, 4=B, 5=C (active-low)
    .label("poll_pad_hi")
    .moveBAbsLToDn(0x00a10003, 1)
    .andImmWDn(0x003f, 1)
    .w16(0x0a41).w16(0x003f) // EORI.W #$3F, d1 -> 1 = pressed
    .moveDnToDnW(1, 2)
    .moveBAbsLToDn(0x00ff0003, 3)
    .w16(0x4643) // NOT.W d3
    .w16(0xc443) // AND.W d3, d2 -> rising edges
    .moveBDnToAbsL(1, 0x00ff0003)
    .moveq(0, 4) // d4 = dirty UI flag
    // Up (bit 0) -> cursor--
    .btstImmDn(0, 2).beq("md_dn")
    .moveBAbsLToDn(0x00ff0000, 0).tstBDn(0).beq("md_dn")
    .addImmWDn(-1, 0).moveBDnToAbsL(0, 0x00ff0000).moveq(1, 4)
    // Down (bit 1) -> cursor++ (max 5)
    .label("md_dn")
    .btstImmDn(1, 2).beq("md_l")
    .moveBAbsLToDn(0x00ff0000, 0).cmpImmBDn(5, 0).beq("md_l")
    .addqW(1, 0).moveBDnToAbsL(0, 0x00ff0000).moveq(1, 4)
    // Left (bit 2) -> FM modulator TL brightness offset--
    .label("md_l")
    .btstImmDn(2, 2).beq("md_r")
    .moveBAbsLToDn(0x00ff0002, 0).tstBDn(0).beq("md_r")
    .addImmWDn(-2, 0).moveBDnToAbsL(0, 0x00ff0002)
    .moveBImmToInd(0x40, 1).moveBDnToDisp(0, 1, 1).moveq(1, 4)
    // Right (bit 3) -> FM modulator TL brightness offset++
    .label("md_r")
    .btstImmDn(3, 2).beq("md_b")
    .moveBAbsLToDn(0x00ff0002, 0).cmpImmBDn(30, 0).beq("md_b")
    .addqW(2, 0).moveBDnToAbsL(0, 0x00ff0002)
    .moveBImmToInd(0x40, 1).moveBDnToDisp(0, 1, 1).moveq(1, 4)
    // B (bit 4) -> toggle selected channel mute bit & Key-Off YM2612 ($28)
    .label("md_b")
    .btstImmDn(4, 2).beq("md_ui")
    .moveBAbsLToDn(0x00ff0000, 0)
    .moveq(1, 3)
    .andImmWDn(0x0007, 0)
    .w16(0xe12b) // LSL.B d0, d3 (bit mask)
    .moveBAbsLToDn(0x00ff0001, 1)
    .w16(0xb701) // EOR.B d3, d1
    .moveBDnToAbsL(1, 0x00ff0001)
    .moveBImmToInd(0x28, 1).moveBDnToDisp(0, 1, 1)
    .moveq(1, 4)
    // Patch VDP Plane A cursor glyph on dirty
    .label("md_ui")
    .tstBDn(4).beq("chk_paused")
    .moveImmLToAbsL(0x43040003, 0x00c00004) // VRAM write $C304 (row 6 col 2)
    .moveBAbsLToDn(0x00ff0000, 0)
    .addImmWDn(1 + 0x30 - 0x20, 0) // ASCII '0'..'5' tile
    .w16(0x3c80) // MOVE.W d0, (a6)
    .moveBAbsLToDn(0x00ff0002, 0)
    .addImmWDn(1 + 0x30 - 0x20, 0)
    .w16(0x3c80)
    .label("chk_paused")
    .tstBDn(6)
    .beq("op_vblank") // Wait next VBlank while paused
    .bra("vm_loop")

    // Opcode 0xFE: Pattern RET -> advance order_idx & load next deduplicated bar pattern
    .label("op_pat_ret")
    .addqW(1, 5)
    .bsr("load_pat")
    .bra("vm_loop")

    // Subroutine ym_wait: spin until YM2612 status ($A04000) bit 7 == 0
    .label("ym_wait")
    .btstImmInd(7, 1)
    .bne("ym_wait")
    .rts()

    // Subroutine load_pat: a0 = pat_ptrs[order_tbl[d5]] (loops at 0xFF forever)
    .label("load_pat")
    .leaAbsL("order_tbl", 4)
    .moveq(0, 0)
    .moveBAnIdxToDn(4, 5, 0)
    .cmpImmBDn(0xff, 0)
    .bne("lp_ok")
    .moveq(0, 5)
    .moveBIndToDn(4, 0)
    .label("lp_ok")
    .lslW(2, 0) // patId * 4 (32-bit pointer entry)
    .leaAbsL("pat_ptrs", 4)
    .addADnWToAn(0, 4)
    .moveWPostIncToDn(4, 1) // high word
    .moveWPostIncToDn(4, 2) // low word
    // Load 32-bit pattern address cleanly via MOVEA.L -4(a4), a0
    .w16(0x206c).w16(0xfffc)
    .rts();

  const cleanTitle = String(title || "LSDJ-MD").toUpperCase().replace(/[^A-Z0-9 #:/.-]/g, " ").slice(0, 22).padEnd(22, " ");
  const uiLines = [
    "LSDJ-MD   YM2612+PSG 10-CH      ",
    `SONG: ${cleanTitle}    `,
    "--------------------------------",
    "FM1..FM5  4-OP FM SYNTH         ",
    "FM6/DAC   8-BIT PCM DRUMS       ",
    "PSG1..3   SN76489 ARPS          ",
    "PSGN      WHITE NOISE HATS      ",
    "--------------------------------",
    "A:PLAY/PAUSE   START:RESTART    ",
    "BOOTABLE 68000 VDP + YM2612 ROM ",
  ];
  const vdpRegs = [
    0x8004, 0x8144, 0x8230, 0x833c, 0x8407, 0x8578, 0x8600, 0x8700,
    0x8800, 0x8900, 0x8aff, 0x8b00, 0x8c81, 0x8d3f, 0x8e00, 0x8f02,
    0x9001, 0x9100, 0x9200,
  ];
  const vdpFont = buildGenesisVdpFont4bpp(1);
  asm.align2().label("vdp_regs");
  for (const r of vdpRegs) asm.w16(r);
  asm.align2().label("vdp_font").data(vdpFont);
  asm.align2().label("ui_text");
  for (const ln of uiLines) {
    for (let i = 0; i < 32; i++) asm.data([ln.charCodeAt(i) & 0x7f]);
  }
  asm.data([0x00, 0x00]);

  const clampedOrder = order.slice(0, 254);
  asm.label("order_tbl").data(clampedOrder).data([0xff]);
  asm.align2().label("dac_kick").data(dacBank.bank.subarray(dacBank.kickOff, dacBank.kickOff + dacBank.kickLen));
  asm.align2().label("dac_snare_data").data(dacBank.bank.subarray(dacBank.snareOff, dacBank.snareOff + dacBank.snareLen));

  const maxRomEnd = ROM_SIZE - 64;
  const keptPats = [];
  let estPc = asm.pc() + barPatterns.length * 4 + 32;
  for (let i = 0; i < barPatterns.length; i++) {
    if (estPc + barPatterns[i].length + 2 >= maxRomEnd) break;
    keptPats.push(barPatterns[i]);
    estPc += barPatterns[i].length + 2;
  }
  if (!keptPats.length) keptPats.push(new Uint8Array([0xfd, 0xfe]));
  const orderPos = asm.labels.get("order_tbl") - 0x000200;
  for (let i = 0; i < clampedOrder.length; i++) {
    if (clampedOrder[i] >= keptPats.length) clampedOrder[i] = clampedOrder[i] % keptPats.length;
    asm.bytes[orderPos + i] = clampedOrder[i];
  }

  asm.align2().label("pat_ptrs");
  for (let i = 0; i < keptPats.length; i++) asm.w32(`pat_${i}`);
  for (let i = 0; i < keptPats.length; i++) {
    asm.align2().label(`pat_${i}`).data(keptPats[i]);
  }

  const { bytes: vmAndData } = asm.assemble();
  rom.set(vmAndData, 0x000200);

  // Exact 16-bit Sega Mega Drive checksum over words $000200..ROM_END -> stored at $00018E
  let csum = 0;
  for (let i = 0x200; i < rom.length; i += 2) {
    csum = (csum + ((rom[i] << 8) | rom[i + 1])) & 0xffff;
  }
  putU16BE(0x18e, csum);

  return {
    rom,
    bytecodeStats: {
      engine: "68000-bytecode-vm",
      orderLen: clampedOrder.length,
      uniquePatterns: keptPats.length,
      bytecodeBytes: vmAndData.length,
    },
  };
}

export function compileGenesisChipSong(chipSong) {
  const flat = flattenChipSong(chipSong);
  const totalSteps = flat[0].steps.length;
  const groove = chipSong.grooves?.[0] || [6, 6];
  const baseFrames = Math.max(4, Math.round((60 * 60) / (chipSong.bpm * 4)));
  const patches = chipSong.instruments?.length >= 5 ? chipSong.instruments : createDefaultGenesisInstruments();
  const hw = chipSong.hwConfig || { lfoEnable: true, lfoRate: 3, dacEnable: true, ch3Special: false };

  const dacBank = buildGenesisDacBank(hw.dacKit || null);
  const grooves = Array.isArray(chipSong.grooves) && chipSong.grooves.length ? chipSong.grooves : [[6, 6]];
  const tables = Array.isArray(chipSong.tables) ? chipSong.tables : [];
  let activeGrooveIdx = 0;
  const cmds = [];
  const barPatterns = [];
  const barKeyToId = new Map();
  const order = [];
  let barBuf = [];

  // Embed 8-bit PCM DAC Data Block (VGM 0x67 0x66 0x00 <u32 len> <pcm bytes>)
  cmds.push(0x67, 0x66, 0x00, dacBank.bank.length & 0xff, (dacBank.bank.length >> 8) & 0xff, (dacBank.bank.length >> 16) & 0xff, (dacBank.bank.length >> 24) & 0xff);
  for (let i = 0; i < dacBank.bank.length; i++) cmds.push(dacBank.bank[i]);

  const ym0 = (reg, val) => {
    cmds.push(0x52, reg & 0xff, val & 0xff);
    barBuf.push(0x01, reg & 0xff, val & 0xff);
  };
  const ym1 = (reg, val) => {
    cmds.push(0x53, reg & 0xff, val & 0xff);
    barBuf.push(0x02, reg & 0xff, val & 0xff);
  };
  const psg = (val) => {
    cmds.push(0x50, val & 0xff);
    barBuf.push(0x03, val & 0xff);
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

  ym0(0x22, hw.lfoEnable !== false ? (0x08 | ((hw.lfoRate ?? 3) & 7)) : 0x00);
  ym0(0x27, hw.ch3Special ? 0x40 : 0x00); // Channel 3 Special Mode if enabled
  ym0(0x2b, hw.dacEnable !== false ? 0x80 : 0x00);

  const opOffsets = [0x00, 0x08, 0x04, 0x0c];
  const loadFmPatch = (i, patchIdx) => {
    const p = patches[clamp(patchIdx, 0, patches.length - 1)] || patches[0];
    const port = i < 3 ? ym0 : ym1;
    const ch = i < 3 ? i : i - 3;
    const algoFb = (((p.fb ?? 4) & 7) << 3) | ((p.algo ?? 4) & 7);
    const panBits = (p.pan ?? 0xc0) & 0xc0;
    const amsBits = ((p.ams ?? 0) & 3) << 4;
    const fmsBits = (p.fms ?? 0) & 7;
    port(0xb0 + ch, algoFb);
    port(0xb4 + ch, panBits | amsBits | fmsBits);
    for (let op = 0; op < 4; op++) {
      const o = ch + opOffsets[op];
      const dt = (p.dt?.[op] ?? 0) & 0x07;
      const mul = (p.mul?.[op] ?? 1) & 0x0f;
      const rs = (p.rs?.[op] ?? 0) & 0x03;
      const ar = (p.ar?.[op] ?? 31) & 0x1f;
      const dr = (p.dr?.[op] ?? 8) & 0x1f;
      const sr = (p.sr?.[op] ?? 2) & 0x1f;
      const sl = (p.sl?.[op] ?? 2) & 0x0f;
      const rr = (p.rr?.[op] ?? 6) & 0x0f;
      const ssg = (p.ssg?.[op] ?? 0) & 0x0f;
      port(0x30 + o, (dt << 4) | mul);
      port(0x40 + o, (p.tl?.[op] ?? 16) & 0x7f);
      port(0x50 + o, (rs << 6) | ar);
      port(0x60 + o, dr);
      port(0x70 + o, sr);
      port(0x80 + o, (sl << 4) | rr);
      port(0x90 + o, ssg);
    }
  };
  const fmPatchIdx = [0, 1, 2, 3, 4];
  for (let i = 0; i < 5; i++) {
    const keyCh = i < 3 ? i : i + 1;
    ym0(0x28, keyCh);
    loadFmPatch(i, fmPatchIdx[i]);
  }
  psg(0x9f); psg(0xbf); psg(0xdf); psg(0xff);

  const fmTicks = [0, 0, 0, 0, 0];
  const fmActive = [false, false, false, false, false];
  const psgEnv = [0, 0, 0, 0];
  let dacBurst = 0;
  let dacKind = 0;
  let totalFrames = 0;

  for (let step = 0; step < totalSteps; step++) {
    if (step > 0 && step % 16 === 0) flushBar();
    for (let ch = 0; ch < 10; ch++) {
      const evG = flat[ch]?.steps?.[step];
      if (evG?.fxCmd === "G") activeGrooveIdx = clamp(evG.fxVal & 0x07, 0, grooves.length - 1);
    }
    const curGroove = grooves[activeGrooveIdx] || groove;
    const swingRatio = (curGroove[step % curGroove.length] || 6) / 6;
    const stepFrames = Math.max(3, Math.round(baseFrames * swingRatio));

    for (let f = 0; f < stepFrames; f++) {
      if (f === 0) {
        for (let i = 0; i < 5; i++) {
          const ev = flat[i].steps[step];
          const port = i < 3 ? ym0 : ym1;
          const ch = i < 3 ? i : i - 3;
          const keyCh = i < 3 ? i : i + 1;
          if (ev.fxCmd === "O") port(0xb4 + ch, ev.fxVal & 0xff);
          if (ev.fxCmd === "L") ym0(0x22, 0x08 | (ev.fxVal & 7));
          if (ev.kill || ev.fxCmd === "K") {
            ym0(0x28, keyCh);
            fmActive[i] = false;
          } else if (ev.midi > 0) {
            const wantPatch = clamp(ev.ins ?? fmPatchIdx[i], 0, patches.length - 1);
            if (wantPatch !== fmPatchIdx[i]) {
              ym0(0x28, keyCh);
              fmPatchIdx[i] = wantPatch;
              loadFmPatch(i, wantPatch);
            }
            const p = patches[fmPatchIdx[i]];
            const tlOv = ev.fxCmd === "E" ? (ev.fxVal & 0x7f) : (p.tlTable?.[0] ?? null);
            if (tlOv !== null) {
              port(0x40 + ch + opOffsets[p.modOp ?? 0], tlOv & 0x7f);
            }
            const pOff = ev.fxCmd === "P" ? (ev.fxVal > 127 ? ev.fxVal - 256 : ev.fxVal) : 0;
            const detune = ev.fxCmd === "F" ? ((ev.fxVal & 0x0f) - 8) * 3 : 0;
            const midi = clamp(ev.midi + pOff, 24, 96);
            const { block, fnum: baseFn } = ymFnumBlock(midiToHz(midi));
            const fnum = clamp(baseFn + detune, 1, 2047);
            ym0(0x28, keyCh);
            port(0xa4 + ch, (block << 3) | ((fnum >> 8) & 0x07));
            port(0xa0 + ch, fnum & 0xff);
            ym0(0x28, 0xf0 | keyCh);
            fmTicks[i] = 0;
            fmActive[i] = true;
          }
        }
        const dacEv = flat[5].steps[step];
        if (dacEv.midi > 0) { dacBurst = 3; dacKind = dacEv.midi >= 40 ? 1 : 0; }

        for (let p = 0; p < 3; p++) {
          const ev = flat[6 + p].steps[step];
          if (ev.kill) psgEnv[p] = 0;
          else if (ev.midi > 0) {
            const div = clamp(Math.round(3579545 / (32 * midiToHz(Math.max(48, ev.midi)))), 1, 1023);
            psg(0x80 | (p << 5) | (div & 0x0f));
            psg((div >> 4) & 0x3f);
            psgEnv[p] = 8;
          }
          psg(0x90 | (p << 5) | (15 - psgEnv[p]));
        }

        const hatEv = flat[9].steps[step];
        if (hatEv.midi > 0) { psg(0xe4); psgEnv[3] = 10; psg(0xf0 | (15 - psgEnv[3])); }
      } else {
        for (let i = 0; i < 5; i++) {
          if (fmActive[i]) {
            fmTicks[i]++;
            const p = patches[fmPatchIdx[i]];
            if (p.tlTable && fmTicks[i] < p.tlTable.length) {
              const port = i < 3 ? ym0 : ym1;
              const ch = i < 3 ? i : i - 3;
              port(0x40 + ch + opOffsets[p.modOp ?? 0], p.tlTable[fmTicks[i]] & 0x7f);
            }
          }
        }
        for (let p = 0; p < 3; p++) {
          if (psgEnv[p] > 0) { psgEnv[p] = Math.max(0, psgEnv[p] - 2); psg(0x90 | (p << 5) | (15 - psgEnv[p])); }
        }
        if (psgEnv[3] > 0) { psgEnv[3] = Math.max(0, psgEnv[3] - 4); psg(0xf0 | (15 - psgEnv[3])); }
      }

      // Stream real 8-bit PCM DAC samples from VGM Data Block via 0xE0 seek + 0x80..0x8F interleaved waits
      if (dacBurst > 0 && hw.dacEnable !== false) {
        if (dacBurst === 3) {
          const off = dacKind === 0 ? dacBank.kickOff : dacBank.snareOff;
          cmds.push(0xe0, off & 0xff, (off >> 8) & 0xff, (off >> 16) & 0xff, (off >> 24) & 0xff);
          barBuf.push(0x04, dacKind & 1); // 68000 native DAC burst opcode
        }
        // Stream 64 PCM samples across the 735-sample NTSC frame (~4 kHz crisp retro DAC)
        for (let s = 0; s < 61; s++) cmds.push(0x8c); // Write DAC byte + wait 12 samples (61 * 12 = 732)
        cmds.push(0x72); // Remaining 3 samples -> exact 735 samples/frame
        dacBurst--;
      } else {
        cmds.push(0x62);
      }
      barBuf.push(0xfd); // 68000 VBlank wait opcode
      totalFrames++;
    }
  }

  for (const keyCh of [0, 1, 2, 4, 5]) ym0(0x28, keyCh);
  psg(0x9f); psg(0xbf); psg(0xdf); psg(0xff);
  flushBar();
  cmds.push(0x66);
  if (!barPatterns.length) {
    barPatterns.push(new Uint8Array([0xfd, 0xfe]));
    order.push(0);
  }

  const vgm = buildVgmFile(new Uint8Array(cmds), totalFrames * 735);
  const { rom, bytecodeStats } = buildGenesisBytecodeRom(chipSong.title, order, barPatterns, dacBank);
  return { rom, vgm, bytecodeStats, chipSong };
}

export function buildNativeGenesisFromDecodedLsdj(source, opts = {}) {
  const roles = extractMusicalRoles(source);
  if (opts.title) roles.title = opts.title;
  const chipSong = arrangeRolesToGenesisSong(roles);
  return compileGenesisChipSong(chipSong);
}
