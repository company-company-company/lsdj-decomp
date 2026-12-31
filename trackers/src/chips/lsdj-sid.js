// Native 3-Channel + Analog Filter LSDj-SID Engine (src/chips/lsdj-sid.js)
// Built from scratch for Commodore 64 MOS 6581 / 8580 SID:
//   - V1: Pulse Lead routed through the 6581 Resonant Analog Filter ($D415-$D418)
//         with 60 Hz 12-bit PWM & Filter Cutoff Sweep Tables!
//   - V2: Combined Saw+Pulse Chord Arpeggio Voice + Multiplexed 2-frame Hard-Restart Noise Snares
//   - V3: Deep Saw/Tri Bassline + Multiplexed 1-frame Pitch-Drop Triangle Kicks
//   - Live-editable hwConfig: filterMode (LP/BP/HP), filterRes (0..15), filterRoute (V1/V2/V3), ring/sync
//   - Compiles into genuine PSID v2 .sid with embedded 6502 register-stream player ($1000 init / $100A play)

import {
  createChipSong,
  extractMusicalRoles,
  flattenChipSong,
  packFlatStepsToHierarchy,
  normalizeTimbreProfile,
  midiToHz,
  clamp,
} from "./tracker-core.js";
import { Asm6502 } from "./asm-cpu.js";

const SID_NTSC_FREQ_SCALE = 16777216 / 1022727;

export function createDefaultSidInstruments() {
  return [
    {
      id: 0,
      name: "6581 PWM LEAD",
      wave: 0x41, // Pulse + Gate
      adsr: [0x09, 0x95],
      pwTable: [0x0300, 0x0480, 0x0620, 0x07c0, 0x0680, 0x0500],
      filterCutoffTable: [0x0b80, 0x0a60, 0x0960, 0x08a0, 0x0800],
      ring: false,
      sync: false,
    },
    {
      id: 1,
      name: "ARP+SNARE MUX",
      wave: 0x61, // Combined Saw+Pulse + Gate
      adsr: [0x08, 0x74],
      pw: 0x0500,
      arpIntervals: [0, 3, 7],
      arpEnable: true,
      muxSnare: true,
    },
    {
      id: 2,
      name: "BASS+KICK MUX",
      wave: 0x21, // Sawtooth + Gate
      adsr: [0x07, 0x95],
      muxKick: true,
    },
  ];
}

export function createDefaultSidSong() {
  const v1Bar = [64, 0, 67, 0, 71, 0, 69, 67, 64, 0, 62, 0, 64, 0, 71, 0];
  const v2Bar = [52, 0, 0, 0, 52, 0, 0, 0, 55, 0, 0, 0, 54, 0, 0, 0];
  const v3Bar = [40, 40, 52, 40, 40, 52, 40, 47, 36, 36, 48, 36, 38, 38, 50, 38];
  const mk = (arr, ins) => Array.from({ length: 64 }, (_, i) => ({ midi: arr[i % 16], ins, fxCmd: "", fxVal: 0, kill: false }));

  const song = createChipSong({
    sys: "sid",
    title: "6581 HUBBARD",
    bpm: 134,
    instruments: createDefaultSidInstruments(),
    hwConfig: {
      filterMode: "LP", // LP | BP | HP
      filterCutoff: 0x0a80,
      filterRes: 6,    // 0..15
      filterRoute: 0x01, // Bitmask: V1 lead only (keep bass bright and punchy)
      multispeed: 1,
    },
    channels: [
      { id: "V1", role: "lead", steps: mk(v1Bar, 0) },
      { id: "V2", role: "harmony", steps: mk(v2Bar, 1) },
      { id: "V3", role: "bass", steps: mk(v3Bar, 2) },
    ],
  });
  return packFlatStepsToHierarchy(song);
}

export function arrangeRolesToSidSong(roles) {
  const tp = normalizeTimbreProfile(roles.timbreProfile);
  const dutyToPw = (d) => (d === 0 ? 0x0220 : d === 1 ? 0x0420 : d === 2 ? 0x0800 : 0x0420);
  const adsrFor = (style, atkDec, susRel) =>
    style === "pluck" ? [0x05, 0x34] : style === "sustain" ? [0x0a, 0xd6] : [atkDec, susRel];

  const pw0 = dutyToPw(tp.lead.duty);
  const pw1 = dutyToPw(tp.harmony.duty);
  const instruments = [
    {
      id: 0,
      name: tp.lead.waveStyle === "saw" ? "6581 SAW LEAD" : "6581 PWM LEAD",
      wave: tp.lead.waveStyle === "saw" ? 0x21 : 0x41,
      adsr: adsrFor(tp.lead.envStyle, 0x08, 0x95),
      pw: pw0,
      pwTable: [pw0, clamp(pw0 + 0x0040, 0x0180, 0x0e00), pw0, clamp(pw0 - 0x0040, 0x0180, 0x0e00)],
      filterCutoffTable: [0x0b40, 0x0a60, 0x09c0, 0x0940],
      ring: false,
      sync: false,
    },
    {
      id: 1,
      name: tp.harmony.isArp ? "ARP+SNARE MUX" : "HARM+SNARE",
      wave: tp.harmony.waveStyle === "saw" ? 0x21 : 0x41,
      adsr: adsrFor(tp.harmony.envStyle, 0x08, 0x74),
      pw: pw1,
      arpIntervals: [0, 3, 7],
      arpEnable: Boolean(tp.harmony.isArp),
      muxSnare: Boolean(roles.hasExplicitDrums),
    },
    {
      id: 2,
      name: tp.bass.waveStyle === "sub" ? "TRI BASS" : "SAW BASS",
      wave: tp.bass.waveStyle === "sub" ? 0x11 : 0x21,
      adsr: adsrFor(tp.bass.envStyle, 0x07, 0xb5),
      muxKick: Boolean(roles.hasExplicitDrums),
    },
  ];

  const song = createChipSong({
    sys: "sid",
    title: roles.title,
    bpm: roles.bpm,
    instruments,
    hwConfig: {
      filterMode: "LP",
      filterCutoff: 0x0a80,
      filterRes: 4,
      filterRoute: 0x01,
      multispeed: 1,
      useExplicitDrums: true,
      drumPattern: roles.drumHits.map((h) => (h ? h.kind : null)),
    },
    channels: [
      { id: "V1", role: "lead", steps: roles.lead.map((e) => ({ ...e, ins: 0 })) },
      { id: "V2", role: "harmony", steps: roles.harmony.map((e) => ({ ...e, ins: 1 })) },
      { id: "V3", role: "bass", steps: roles.bass.map((e) => ({ ...e, ins: 2 })) },
    ],
  });
  song.timbreProfile = tp;
  return packFlatStepsToHierarchy(song);
}

export function compileSidChipSong(chipSong, rolesHint = null) {
  const flat = flattenChipSong(chipSong);
  const totalSteps = Math.min(flat[0].steps.length, 256);
  const groove = chipSong.grooves?.[0] || [6, 6];
  const baseFrames = Math.max(4, Math.round((60 * 60) / (chipSong.bpm * 4)));
  const title = (chipSong.title || "LSDJ-SID").slice(0, 31);
  const artist = "LSDJ-SID 6581";

  const insList = chipSong.instruments?.length >= 3 ? chipSong.instruments : createDefaultSidInstruments();
  const ins0 = insList[0];
  const ins1 = insList[1];
  const ins2 = insList[2];
  const hw = chipSong.hwConfig || { filterMode: "LP", filterRes: 6, filterRoute: 0x01, filterCutoff: 0x0980, chipModel: "6581", hardRestart: true, multispeed: 1 };
  const speedMult = hw.multispeed === 2 ? 2 : 1;
  const grooves = Array.isArray(chipSong.grooves) && chipSong.grooves.length ? chipSong.grooves : [[6, 6]];
  const tables = Array.isArray(chipSong.tables) ? chipSong.tables : [];
  let activeGrooveIdx = 0;

  const initRegs = [];
  const modeBits = hw.filterMode === "BP" ? 0x20 : hw.filterMode === "HP" ? 0x40 : hw.filterMode === "NOTCH" ? 0x50 : 0x10;
  const resNib = clamp(hw.filterRes ?? 6, 0, 15);
  const routeNib = (hw.filterRoute ?? 0x01) & 0x07;
  const baseFc = clamp(hw.filterCutoff ?? 0x0980, 0, 2047);
  initRegs.push(0x15, baseFc & 0x07, 0x16, (baseFc >> 3) & 0xff);
  initRegs.push(0x17, (resNib << 4) | routeNib);
  initRegs.push(0x18, modeBits | 0x0f);
  initRegs.push(0x05, ins0.adsr?.[0] ?? 0x09, 0x06, ins0.adsr?.[1] ?? 0x95);
  initRegs.push(0x09, (ins1.pw ?? 0x0500) & 0xff, 0x0a, ((ins1.pw ?? 0x0500) >> 8) & 0x0f);
  initRegs.push(0x0c, ins1.adsr?.[0] ?? 0x08, 0x0d, ins1.adsr?.[1] ?? 0x74);
  initRegs.push(0x13, ins2.adsr?.[0] ?? 0x07, 0x14, ins2.adsr?.[1] ?? 0x95);

  const barPatterns = [];
  const barKeyToId = new Map();
  const order = [];
  let barBuf = [];
  const sidWrite = (reg, val) => barBuf.push(reg & 0x1f, val & 0xff);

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

  const v1Steps = flat[0].steps;
  const v2Steps = flat[1].steps;
  const v3Steps = flat[2].steps;
  const v1WaveOn = (ins0.wave ?? 0x41) | (ins0.ring ? 0x04 : 0) | (ins0.sync ? 0x02 : 0) | 0x01;

  let v1Tick = 0, v1Active = false, v1BaseMidi = 0, v1Tbl = -1, v1Arp = null;
  let v2BaseMidi = 0, v2Tick = 0, v2Arp = null;
  let v3BaseMidi = 0;

  for (let step = 0; step < totalSteps; step++) {
    if (step > 0 && step % 16 === 0) flushBar();
    for (let ch = 0; ch < 3; ch++) {
      const evG = flat[ch]?.steps?.[step];
      if (evG?.fxCmd === "G") activeGrooveIdx = clamp(evG.fxVal & 0x07, 0, grooves.length - 1);
    }
    const curGroove = grooves[activeGrooveIdx] || groove;
    const chord = rolesHint?.barChords?.[Math.floor(step / 16)] || { intervals: ins1.arpIntervals || [0, 3, 7] };
    const beat = step % 16;
    const explicitKind = hw.useExplicitDrums ? (hw.drumPattern?.[step] || null) : null;
    const drum = hw.useExplicitDrums
      ? (explicitKind ? { kind: explicitKind } : null)
      : (rolesHint?.drumHits?.[step] || (
          beat === 0 || beat === 8 || beat === 10 ? { kind: "kick" } :
          beat === 4 || beat === 12 ? { kind: "snare" } : null
        ));
    const swingRatio = (curGroove[step % curGroove.length] || 6) / 6;
    const stepFrames = Math.max(3, Math.round(baseFrames * swingRatio)) * speedMult;

    for (let f = 0; f < stepFrames; f++) {
      // True C64 Hard Restart: 1 frame before next note, gate off & reset ADSR to $0000 for razor-sharp attack!
      if (hw.hardRestart !== false && f === stepFrames - 1 && step + 1 < totalSteps) {
        if (v1Steps[step + 1]?.midi > 0) { sidWrite(0x04, v1WaveOn & 0xfe); sidWrite(0x05, 0x00); sidWrite(0x06, 0x00); }
      }
      if (f === 0) {
        if (hw.hardRestart !== false) {
          sidWrite(0x05, ins0.adsr?.[0] ?? 0x09);
          sidWrite(0x06, ins0.adsr?.[1] ?? 0x95);
        }
        const e0 = v1Steps[step];
        if (e0.fxCmd === "E") {
          const fc = clamp(e0.fxVal * 8, 0, 2047);
          sidWrite(0x15, fc & 0x07); sidWrite(0x16, (fc >> 3) & 0xff);
        }
        if (e0.fxCmd === "F") sidWrite(0x17, ((e0.fxVal & 0x0f) << 4) | routeNib);
        if (e0.fxCmd === "W") {
          const pw = clamp(e0.fxVal * 16, 48, 4047);
          sidWrite(0x02, pw & 0xff); sidWrite(0x03, (pw >> 8) & 0x0f);
        }
        if (e0.kill || e0.fxCmd === "K") { sidWrite(0x04, v1WaveOn & 0xfe); v1Active = false; }
        else if (e0.midi > 0) {
          const pOff = e0.fxCmd === "P" ? (e0.fxVal > 127 ? e0.fxVal - 256 : e0.fxVal) : 0;
          v1BaseMidi = clamp(e0.midi + pOff, 24, 96);
          const waveBits = v1WaveOn | (e0.fxCmd === "R" ? 0x04 : 0) | (e0.fxCmd === "S" ? 0x02 : 0);
          const freq = clamp(Math.round(midiToHz(v1BaseMidi) * SID_NTSC_FREQ_SCALE), 1, 65535);
          sidWrite(0x00, freq & 0xff); sidWrite(0x01, (freq >> 8) & 0xff);
          sidWrite(0x04, waveBits);
          v1Arp = e0.fxCmd === "C" && e0.fxVal > 0 ? [0, (e0.fxVal >> 4) & 0x0f, e0.fxVal & 0x0f] : null;
          v1Tbl = e0.fxCmd === "A" ? clamp(e0.fxVal & 0x0f, 0, Math.max(0, tables.length - 1)) : -1;
          v1Tick = 0; v1Active = true;
        }

        const e1 = v2Steps[step];
        if (e1.kill || e1.fxCmd === "K") {
          v2BaseMidi = 0;
          v2Arp = null;
          sidWrite(0x0b, (ins1.wave ?? 0x61) & 0xfe);
        } else if (e1.midi > 0) {
          v2BaseMidi = e1.midi;
          v2Arp = e1.fxCmd === "C" && e1.fxVal > 0 ? [0, (e1.fxVal >> 4) & 0x0f, e1.fxVal & 0x0f] : null;
        }
        v2Tick = 0;

        if (ins1.muxSnare !== false && (drum?.kind === "snare" || drum?.kind === "hat" || drum?.kind === "metal")) {
          const nFreq = drum.kind === "snare" ? 0x2600 : drum.kind === "metal" ? 0x4200 : 0x6200;
          sidWrite(0x07, nFreq & 0xff); sidWrite(0x08, (nFreq >> 8) & 0xff);
          sidWrite(0x0b, 0x81);
        } else if (v2BaseMidi > 0) {
          const freq = clamp(Math.round(midiToHz(v2BaseMidi) * SID_NTSC_FREQ_SCALE), 1, 65535);
          sidWrite(0x07, freq & 0xff); sidWrite(0x08, (freq >> 8) & 0xff);
          if (e1.midi > 0) sidWrite(0x0b, (ins1.wave ?? 0x61) & 0xfe);
          sidWrite(0x0b, ins1.wave ?? 0x61);
        } else {
          sidWrite(0x0b, (ins1.wave ?? 0x61) & 0xfe);
        }

        const e2 = v3Steps[step];
        if (e2.kill || e2.fxCmd === "K") {
          v3BaseMidi = 0;
          sidWrite(0x12, (ins2.wave ?? 0x21) & 0xfe);
        } else if (e2.midi > 0) {
          v3BaseMidi = e2.midi;
        }

        if (ins2.muxKick !== false && drum?.kind === "kick") {
          sidWrite(0x0e, 0x00); sidWrite(0x0f, 0x0b); sidWrite(0x12, 0x11);
        } else if (v3BaseMidi > 0) {
          const freq = clamp(Math.round(midiToHz(v3BaseMidi) * SID_NTSC_FREQ_SCALE), 1, 65535);
          sidWrite(0x0e, freq & 0xff); sidWrite(0x0f, (freq >> 8) & 0xff);
          if (e2.midi > 0) sidWrite(0x12, (ins2.wave ?? 0x21) & 0xfe);
          sidWrite(0x12, ins2.wave ?? 0x21);
        } else {
          sidWrite(0x12, (ins2.wave ?? 0x21) & 0xfe);
        }
      } else {
        if (v1Active) {
          const pwTbl = ins0.pwTable || [0x0400, 0x0600];
          const fcTbl = ins0.filterCutoffTable || [baseFc, Math.max(64, baseFc - 240), Math.max(64, baseFc - 420)];
          const pw = pwTbl[v1Tick % pwTbl.length];
          const fc = fcTbl[Math.min(v1Tick, fcTbl.length - 1)];
          sidWrite(0x02, pw & 0xff); sidWrite(0x03, (pw >> 8) & 0x0f);
          sidWrite(0x15, fc & 0x07); sidWrite(0x16, (fc >> 3) & 0xff);
          if (v1Arp && v1BaseMidi > 0) {
            const semi = v1Arp[v1Tick % v1Arp.length] || 0;
            const freq = clamp(Math.round(midiToHz(clamp(v1BaseMidi + semi, 24, 96)) * SID_NTSC_FREQ_SCALE), 1, 65535);
            sidWrite(0x00, freq & 0xff); sidWrite(0x01, (freq >> 8) & 0xff);
          } else if (v1Tbl >= 0 && tables[v1Tbl]?.rows?.length && v1BaseMidi > 0) {
            const row = tables[v1Tbl].rows[v1Tick % tables[v1Tbl].rows.length];
            if (row?.tsp) {
              const freq = clamp(Math.round(midiToHz(clamp(v1BaseMidi + row.tsp, 24, 96)) * SID_NTSC_FREQ_SCALE), 1, 65535);
              sidWrite(0x00, freq & 0xff); sidWrite(0x01, (freq >> 8) & 0xff);
            }
          }
          v1Tick++;
        }

        if (ins2.muxKick !== false && drum?.kind === "kick") {
          if (f === 1) { sidWrite(0x0e, 0x40); sidWrite(0x0f, 0x04); }
          else if (f === 2 && v3BaseMidi > 0) {
            const freq = clamp(Math.round(midiToHz(v3BaseMidi) * SID_NTSC_FREQ_SCALE), 1, 65535);
            sidWrite(0x0e, freq & 0xff); sidWrite(0x0f, (freq >> 8) & 0xff);
            sidWrite(0x12, ins2.wave ?? 0x21);
          }
        }

        const doV2Arp = Boolean(v2Arp) || ins1.arpEnable === true;
        if (f >= 2 && v2BaseMidi > 0 && doV2Arp) {
          const intervals = v2Arp || chord.intervals;
          const arpNote = v2BaseMidi + (intervals[v2Tick % intervals.length] || 0);
          const freq = clamp(Math.round(midiToHz(arpNote) * SID_NTSC_FREQ_SCALE), 1, 65535);
          sidWrite(0x07, freq & 0xff); sidWrite(0x08, (freq >> 8) & 0xff);
          sidWrite(0x0b, ins1.wave ?? 0x61);
          v2Tick++;
        } else if (f === 2 && ins1.muxSnare !== false && (drum?.kind === "snare" || drum?.kind === "hat" || drum?.kind === "metal")) {
          if (v2BaseMidi > 0) {
            const freq = clamp(Math.round(midiToHz(v2BaseMidi) * SID_NTSC_FREQ_SCALE), 1, 65535);
            sidWrite(0x07, freq & 0xff); sidWrite(0x08, (freq >> 8) & 0xff);
            sidWrite(0x0b, ins1.wave ?? 0x61);
          } else {
            sidWrite(0x0b, 0x80);
          }
        }
      }

      barBuf.push(0xfd); // End-of-frame yield opcode
    }
  }
  flushBar();
  if (!barPatterns.length) {
    barPatterns.push(new Uint8Array([0xfd, 0xfe]));
    order.push(0);
  }

  // Assemble native 6502 SID Pattern-Call Bytecode Sequencer VM at $1000
  // Zero-page: $FB/$FC = pat_ptr, $FD = order_idx
  const asm = new Asm6502(0x1000);
  asm.label("init");
  if (speedMult > 1) {
    // 2x CIA1 Timer A multispeed (~100/120 Hz): $DC04/$DC05 = $267C
    asm.ldaImm(0x7c).staAbs(0xdc04).ldaImm(0x26).staAbs(0xdc05);
  }
  // Initialize static SID filter & ADSR registers once
  for (let i = 0; i < initRegs.length; i += 2) {
    asm.ldaImm(initRegs[i + 1]).staAbs(0xd400 + initRegs[i]);
  }
  asm
    .ldaImm(0x00)
    .staZp(0xfd)
    .jsr("load_pat")
    .rts()

    .label("load_pat")
    .ldxZp(0xfd)
    .ldaAbsX("order_tbl")
    .cmpImm(0xff)
    .bne("load_ok")
    .ldaImm(0x00)
    .staZp(0xfd)
    .tax()
    .ldaAbsX("order_tbl")
    .label("load_ok")
    .tax()
    .ldaAbsX("pat_lo")
    .staZp(0xfb)
    .ldaAbsX("pat_hi")
    .staZp(0xfc)
    .rts()

    .label("play")
    .ldyImm(0x00)
    .label("read_loop")
    .ldaIndY(0xfb)
    .incZp(0xfb)
    .bne("no_hi1")
    .incZp(0xfc)
    .label("no_hi1")
    .cmpImm(0xfd) // End-of-frame yield -> RTS
    .beq("frame_done")
    .cmpImm(0xfe) // Pattern RET -> advance order_idx & load next bar pattern
    .beq("pat_ret")
    .tax()
    .ldaIndY(0xfb)
    .incZp(0xfb)
    .bne("no_hi2")
    .incZp(0xfc)
    .label("no_hi2")
    .staAbsX(0xd400)
    .jmp("read_loop")

    .label("frame_done")
    .rts()

    .label("pat_ret")
    .incZp(0xfd)
    .jsr("load_pat")
    .jmp("read_loop");

  const clampedOrder = order.slice(0, 254);
  asm.label("order_tbl").data(clampedOrder).emit(0xff);

  const maxSidEnd = 0xcfe0;
  const keptPats = [];
  let estPc = asm.pc() + barPatterns.length * 2 + 16;
  for (let i = 0; i < barPatterns.length; i++) {
    if (estPc + barPatterns[i].length >= maxSidEnd) break;
    keptPats.push(barPatterns[i]);
    estPc += barPatterns[i].length;
  }
  if (!keptPats.length) keptPats.push(new Uint8Array([0xfd, 0xfe]));
  const orderPos = asm.labels.get("order_tbl") - 0x1000;
  for (let i = 0; i < clampedOrder.length; i++) {
    if (clampedOrder[i] >= keptPats.length) clampedOrder[i] = clampedOrder[i] % keptPats.length;
    asm.bytes[orderPos + i] = clampedOrder[i];
  }

  asm.label("pat_lo");
  for (let i = 0; i < keptPats.length; i++) asm.lo(`pat_${i}`);
  asm.label("pat_hi");
  for (let i = 0; i < keptPats.length; i++) asm.hi(`pat_${i}`);
  for (let i = 0; i < keptPats.length; i++) {
    asm.label(`pat_${i}`).data(keptPats[i]);
  }

  const { bytes: vmAndData, labels } = asm.assemble();
  const initAddr = labels.get("init");
  const playAddr = labels.get("play");

  const header = new Uint8Array(124);
  const putStr = (off, s, max) => { for (let i = 0; i < Math.min(s.length, max); i++) header[off + i] = s.charCodeAt(i) & 0x7f; };
  const putU16BE = (off, v) => { header[off] = (v >> 8) & 0xff; header[off + 1] = v & 0xff; };
  const putU32BE = (off, v) => { header[off] = (v >>> 24) & 0xff; header[off + 1] = (v >>> 16) & 0xff; header[off + 2] = (v >>> 8) & 0xff; header[off + 3] = v & 0xff; };

  putStr(0x00, "PSID", 4);
  putU16BE(0x04, 2);
  putU16BE(0x06, 0x007c);
  putU16BE(0x08, 0x1000);
  putU16BE(0x0a, initAddr);
  putU16BE(0x0c, playAddr);
  putU16BE(0x0e, 1);
  putU16BE(0x10, 1);
  putU32BE(0x12, speedMult > 1 ? 1 : 0);
  putStr(0x16, title, 31);
  putStr(0x36, artist, 31);
  putStr(0x56, "2026 Chiptunes", 31);
  putU16BE(0x76, 0x0018); // NTSC 60 Hz + MOS 6581

  const sid = new Uint8Array(header.length + vmAndData.length);
  sid.set(header, 0);
  sid.set(vmAndData, header.length);
  const prg = buildSidInteractivePrg(title, initAddr, playAddr, vmAndData, hw);
  return {
    sid,
    prg,
    bytecodeStats: {
      engine: "6502-sid-bytecode-vm",
      orderLen: clampedOrder.length,
      uniquePatterns: keptPats.length,
      bytecodeBytes: vmAndData.length,
      playAddr,
    },
    chipSong,
  };
}

/**
 * Build a genuine bootable Commodore 64 (.prg) binary loaded at $0801:
 *   - BASIC v2 autostart stub: `10 SYS 2061` ($0801..$080C)
 *   - 6502 VIC-II tracker UI at $080D ($0400 screen RAM + $D800 color RAM)
 *   - Joystick Port 2 ($DC00) live 6581 filter cutoff (L/R), resonance (U/D), and Fire play/stop
 *   - Embedded 6502 SID bytecode player at $1000!
 */
export function buildSidInteractivePrg(title, initAddr, playAddr, sidVmBytes, hw = {}) {
  const LOAD = 0x0801;
  const CODE_START = 0x080d;
  const SID_ORG = 0x1000;
  const totalMem = SID_ORG + sidVmBytes.length - LOAD;
  const buf = new Uint8Array(2 + totalMem);
  // 2-byte little-endian C64 PRG load address ($0801)
  buf[0] = LOAD & 0xff;
  buf[1] = (LOAD >> 8) & 0xff;

  // BASIC v2 stub: 10 SYS 2061
  const stub = [0x0b, 0x08, 0x0a, 0x00, 0x9e, 0x32, 0x30, 0x36, 0x31, 0x00, 0x00, 0x00];
  buf.set(stub, 2);

  // Convert ASCII -> C64 uppercase screen code
  const toScr = (ch) => {
    const c = ch.toUpperCase().charCodeAt(0);
    if (c >= 0x40 && c <= 0x5f) return c - 0x40;
    return c & 0x3f;
  };
  const cleanTitle = String(title || "LSDJ-SID").toUpperCase().replace(/[^A-Z0-9 #:/.-]/g, " ").slice(0, 24).padEnd(24, " ");
  const lines = [
    "LSDJ-SID   MOS 6581/8580 TRACKER",
    `SONG: ${cleanTitle}  `,
    "--------------------------------",
    "V1/V2/V3 + ANALOG SVF FILTER    ",
    "JOY2 L/R:CUTOFF   U/D:RESONANCE ",
    "FIRE:PLAY  1/2/3:MUTE  F:FLT    ",
    "STAT: P  LP  123  FC:--         ",
  ];

  // Zero-page: $02=playing(1/0), $03=fc_hi, $04=res_nib, $05=prev_fire, $06=route_nib,
  // $07=joy_flt_override, $08=flt_mode_idx(0..3), $09=voice_mute($07), $0A=prev_key
  const baseFcHi = clamp(((hw.filterCutoff ?? 0x0500) >> 3) & 0xff, 8, 250);
  const baseRes = clamp(hw.filterRes ?? 11, 0, 15);
  const baseRoute = (hw.filterRoute ?? 0x05) & 0x07;
  const initModeIdx = hw.filterMode === "BP" ? 1 : hw.filterMode === "HP" ? 2 : hw.filterMode === "NOTCH" ? 3 : 0;
  const modeBits = initModeIdx === 1 ? 0x20 : initModeIdx === 2 ? 0x40 : initModeIdx === 3 ? 0x50 : 0x10;
  const asm = new Asm6502(CODE_START);
  asm
    .label("entry")
    .emit(0x78) // SEI
    .ldaImm(0x00).staAbs(0xd020).staAbs(0xd021) // black border + bg
    .ldxImm(0x00)
    .label("clr")
    .ldaImm(0x20)
    .staAbsX(0x0400).staAbsX(0x0500).staAbsX(0x0600).staAbsX(0x0700)
    .ldaImm(0x07) // warm yellow/amber PETSCII text
    .staAbsX(0xd800).staAbsX(0xd900).staAbsX(0xda00).staAbsX(0xdb00)
    .inx().bne("clr")
    // Copy UI lines to screen RAM ($04A0 = row 4)
    .ldxImm(0x00)
    .label("txt")
    .ldaAbsX("ui_scr").cmpImm(0xff).beq("txt_done")
    .staAbsX(0x04a0).inx().bne("txt")
    .label("txt_done")
    .ldaImm(0x01).staZp(0x02)
    .ldaImm(baseFcHi).staZp(0x03)
    .ldaImm(baseRes).staZp(0x04)
    .ldaImm(0x00).staZp(0x05)
    .ldaImm(baseRoute).staZp(0x06)
    .ldaImm(0x00).staZp(0x07) // joy_flt_override = 0 until user moves Joy2 L/R/U/D
    .ldaImm(initModeIdx).staZp(0x08)
    .ldaImm(0x07).staZp(0x09) // voices 1/2/3 all unmuted
    .ldaImm(0x00).staZp(0x0a) // prev_key
    .jsr(initAddr)
    .label("frame")
    .label("rw0").ldaAbs(0xd012).cmpImm(0xf0).bne("rw0")
    .label("rw1").ldaAbs(0xd012).cmpImm(0xf0).beq("rw1")
    // Read Joystick Port 2 ($DC00 active low): bit0=U, bit1=D, bit2=L, bit3=R, bit4=Fire
    .ldaAbs(0xdc00).emit(0x49, 0xff).andImm(0x1f).tax() // X = pressed mask
    // Fire edge toggles play/pause
    .txa().andImm(0x10).beq("no_fire")
    .ldaZp(0x05).bne("chk_lr")
    .ldaImm(0x01).staZp(0x05)
    .ldaZp(0x02).emit(0x49, 0x01).staZp(0x02)
    .bne("unpause_sid").ldaImm(0x00).staAbs(0xd418)
    .jmp("chk_lr")
    .label("unpause_sid").ldyZp(0x08).ldaAbsY("flt_modes").oraImm(0x0f).staAbs(0xd418)
    .jmp("chk_lr")
    .label("no_fire").ldaImm(0x00).staZp(0x05)
    .label("chk_lr")
    .txa().andImm(0x0f).beq("chk_keys")
    .ldaImm(0x01).staZp(0x07)
    .txa().andImm(0x04).beq("chk_r").decZp(0x03)
    .label("chk_r").txa().andImm(0x08).beq("chk_u").incZp(0x03)
    .label("chk_u").txa().andImm(0x01).beq("chk_d").incZp(0x04)
    .label("chk_d").txa().andImm(0x02).beq("chk_keys").decZp(0x04)
    // Read Keyboard / Port B ($DC01 active low): bit0=V1 mute, bit1=V2 mute, bit2=V3 mute, bit3=filter mode cycle
    .label("chk_keys")
    .ldaAbs(0xdc01).emit(0x49, 0xff).andImm(0x0f).tax()
    .ldaZp(0x0a).emit(0x49, 0xff).staZp(0x0b)
    .txa().emit(0x25, 0x0b).tay() // Y = rising edge keys
    .stxZp(0x0a)
    .tya().andImm(0x07).beq("chk_fmode")
    .emit(0x45, 0x09).staZp(0x09) // toggle voice mute bits 0..2
    .label("chk_fmode")
    .tya().andImm(0x08).beq("run_play")
    .incZp(0x08).ldaZp(0x08).andImm(0x03).staZp(0x08)
    .ldaZp(0x02).beq("run_play")
    .ldyZp(0x08).ldaAbsY("flt_modes").oraImm(0x0f).staAbs(0xd418)
    .label("run_play")
    .ldaZp(0x02).beq("apply_flt")
    .jsr(playAddr)
    // Enforce live voice mutes on gate registers ($D404, $D40B, $D412)
    .ldaZp(0x09).andImm(0x01).bne("vm1").ldaImm(0x00).staAbs(0xd404)
    .label("vm1").ldaZp(0x09).andImm(0x02).bne("vm2").ldaImm(0x00).staAbs(0xd40b)
    .label("vm2").ldaZp(0x09).andImm(0x04).bne("apply_flt").ldaImm(0x00).staAbs(0xd412)
    .label("apply_flt")
    .ldaZp(0x07).beq("draw_sid_ui")
    .ldaZp(0x03).staAbs(0xd416)
    .ldaZp(0x04).andImm(0x0f).staZp(0x04).aslA().aslA().aslA().aslA().oraZp(0x06).staAbs(0xd417)
    // Live VIC-II Screen RAM status update at row 10 ($0590 + 6 = $0596)
    .label("draw_sid_ui")
    .ldaZp(0x02).beq("ui_paus").ldaImm(0x10).jmp("ui_ps") // 'P'
    .label("ui_paus").ldaImm(0x13) // 'S'
    .label("ui_ps").staAbs(0x0596)
    .ldyZp(0x08).ldaAbsY("flt_ch0").staAbs(0x0599).ldaAbsY("flt_ch1").staAbs(0x059a)
    .ldaZp(0x09).andImm(0x01).beq("u1m").ldaImm(0x31).jmp("u1w").label("u1m").ldaImm(0x2d).label("u1w").staAbs(0x059d)
    .ldaZp(0x09).andImm(0x02).beq("u2m").ldaImm(0x32).jmp("u2w").label("u2m").ldaImm(0x2d).label("u2w").staAbs(0x059e)
    .ldaZp(0x09).andImm(0x04).beq("u3m").ldaImm(0x33).jmp("u3w").label("u3m").ldaImm(0x2d).label("u3w").staAbs(0x059f)
    .ldaZp(0x03).lsrA().lsrA().lsrA().lsrA().tax().ldaAbsX("hex_scr").staAbs(0x05a5)
    .ldaZp(0x03).andImm(0x0f).tax().ldaAbsX("hex_scr").staAbs(0x05a6)
    .jmp("frame")
    .label("flt_modes").data([0x10, 0x20, 0x40, 0x50])
    .label("flt_ch0").data([toScr("L"), toScr("B"), toScr("H"), toScr("N")])
    .label("flt_ch1").data([toScr("P"), toScr("P"), toScr("P"), toScr("T")])
    .label("hex_scr").data(Array.from("0123456789ABCDEF", toScr))
    .label("ui_scr");
  for (const ln of lines) {
    for (let i = 0; i < 32; i++) asm.emit(toScr(ln[i] || " "));
    for (let i = 32; i < 40; i++) asm.emit(0x20);
  }
  asm.emit(0xff);

  const { bytes: stubCode } = asm.assemble();
  buf.set(stubCode, 2 + (CODE_START - LOAD));
  buf.set(sidVmBytes, 2 + (SID_ORG - LOAD));
  return buf;
}

export function buildNativeSidFromDecodedLsdj(source, opts = {}) {
  const roles = extractMusicalRoles(source);
  if (opts.title) roles.title = opts.title;
  const chipSong = arrangeRolesToSidSong(roles);
  return compileSidChipSong(chipSong, roles);
}
