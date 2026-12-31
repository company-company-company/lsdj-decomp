// Native 5-Channel LSDj-NES Engine (src/chips/lsdj-nes.js)
// Built from scratch for the Ricoh 2A03 APU:
//   - PU1:  Pulse 1 with 60 Hz Duty-Cycle & Volume Tables + 2A03 Hardware Sweep ($4001)
//   - PU2:  Pulse 2 with 60 Hz Arpeggio/Chord Tables + Duty Table
//   - TRI:  Triangle Bass/Lead with hardware Linear-Counter gating ($4008)
//   - NOI:  Noise with 15-bit white mode AND 93-step metallic periodic loop mode ($400E bit 7)
//   - DMC:  1-bit Delta-Modulated Kick / Snare / Sunsoft Slap-Bass channel ($4010-$4013 / $4011)
// Exports playable UNROM .nes cartridges AND honours full LSDj Song->Chain->Phrase->Table editing.

import { encodeNesApuFrames, buildNesJukeboxRom } from "../nes-rom.js";
import { Asm6502 } from "./asm-cpu.js";
import { buildNesChrFont8k } from "./rom-font.js";
import {
  createChipSong,
  extractMusicalRoles,
  flattenChipSong,
  packFlatStepsToHierarchy,
  normalizeTimbreProfile,
  midiToHz,
  clamp,
} from "./tracker-core.js";

export function createDefaultNesInstruments() {
  return [
    {
      id: 0,
      name: "LEAD PLUCK",
      channel: "PU1",
      duty: 2,
      dutyTable: [2, 2, 1, 1, 0],
      volTable: [14, 13, 11, 9, 7, 6, 5],
      sweep: 0x08, // $4001 hardware sweep (0x08 = off, bit 7 enables)
    },
    {
      id: 1,
      name: "CHORD ARP",
      channel: "PU2",
      duty: 1,
      dutyTable: [1, 1, 2],
      volTable: [11, 10, 8, 7, 5, 4],
      arpIntervals: [0, 3, 7],
      arpEnable: true,
      sweep: 0x08,
    },
    {
      id: 2,
      name: "TRI PLUCK",
      channel: "TRI",
      linearCounter: 0x38, // Tight Sunsoft linear-counter gate
      gateLastFrame: true,
    },
    {
      id: 3,
      name: "NOI SNARE",
      channel: "NOI",
      metallic: false,
      periodTable: [4, 6, 8, 10],
      volTable: [14, 11, 8, 5, 2, 0],
    },
    {
      id: 4,
      name: "METAL TOM",
      channel: "NOI",
      metallic: true, // 93-step 2A03 periodic metallic noise!
      periodTable: [5, 7, 9, 11],
      volTable: [12, 9, 6, 3, 0],
    },
    {
      id: 5,
      name: "DMC KICK",
      channel: "DMC",
      dmcRate: 12,
      dmcPop: [0x6c, 0x1c, 0x58, 0x28, 0x40],
    },
  ];
}

/**
 * Create a ready-to-play native 5-channel LSDj-NES starter song (D minor heroic 2A03 groove).
 */
export function createDefaultNesSong() {
  const leadBar = [62, 0, 65, 0, 69, 0, 67, 65, 62, 0, 60, 0, 62, 0, 69, 0];
  const leadBar2 = [74, 0, 72, 0, 69, 0, 67, 65, 64, 0, 67, 0, 69, 0, 0, 0];
  const harmBar = [57, 0, 0, 0, 57, 0, 0, 0, 53, 0, 0, 0, 55, 0, 0, 0];
  const bassBar = [38, 38, 50, 38, 38, 50, 38, 45, 34, 34, 46, 34, 36, 36, 48, 36];
  const noiBar = [0, 0, 60, 0, 48, 0, 60, 0, 0, 0, 60, 0, 48, 0, 60, 52];
  const dmcBar = [36, 0, 0, 0, 0, 0, 0, 0, 36, 0, 36, 0, 0, 0, 0, 0];

  const mkSteps = (arr, ins) =>
    Array.from({ length: 64 }, (_, i) => {
      const n = (i >= 16 && i < 32 && arr === leadBar ? leadBar2 : arr)[i % 16];
      return { midi: n, ins, fxCmd: "", fxVal: 0, kill: false };
    });

  const song = createChipSong({
    sys: "nes",
    title: "SUNSOFT PULSE",
    bpm: 138,
    instruments: createDefaultNesInstruments(),
    hwConfig: {
      dmcKit: "SUNSOFT-1BIT",
      metallicToms: true,
    },
    channels: [
      { id: "PU1", role: "lead", steps: mkSteps(leadBar, 0) },
      { id: "PU2", role: "harmony", steps: mkSteps(harmBar, 1) },
      { id: "TRI", role: "bass", steps: mkSteps(bassBar, 2) },
      { id: "NOI", role: "drums", steps: mkSteps(noiBar, 3) },
      { id: "DMC", role: "dpcm", steps: mkSteps(dmcBar, 5) },
    ],
  });
  return packFlatStepsToHierarchy(song);
}

/**
 * Arrange extracted musical roles into a true 5-channel native LSDj-NES ChipSong.
 */
export function arrangeRolesToNesSong(roles) {
  const tp = normalizeTimbreProfile(roles.timbreProfile);
  const volFor = (style, hi) =>
    style === "pluck"
      ? [hi, Math.max(0, hi - 3), Math.max(0, hi - 6), Math.max(0, hi - 9), 0]
      : style === "sustain"
      ? [hi, Math.max(0, hi - 1), Math.max(0, hi - 1), Math.max(0, hi - 2)]
      : [hi, Math.max(0, hi - 1), Math.max(0, hi - 3), Math.max(0, hi - 5), Math.max(0, hi - 6)];

  const instruments = createDefaultNesInstruments().map((ins) => ({ ...ins }));
  instruments[0].duty = tp.lead.duty;
  instruments[0].dutyTable = [tp.lead.duty];
  instruments[0].volTable = volFor(tp.lead.envStyle, 14);
  instruments[1].duty = tp.harmony.duty;
  instruments[1].dutyTable = [tp.harmony.duty];
  instruments[1].volTable = volFor(tp.harmony.envStyle, 11);
  instruments[1].arpEnable = Boolean(tp.harmony.isArp);
  instruments[2].gateLastFrame = tp.bass.envStyle === "pluck";

  const dpcmSteps = roles.drumHits.map((hit) => {
    if (roles.hasExplicitDrums && hit?.kind === "kick") {
      return { midi: 36, ins: 5, fxCmd: "", fxVal: 0, kill: false };
    }
    return { midi: 0, ins: 5, fxCmd: "", fxVal: 0, kill: false };
  });

  const noiSteps = roles.drumHits.map((hit) => {
    if (hit?.kind === "snare") return { midi: 48, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "metal") return { midi: 52, ins: 4, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "hat") return { midi: 60, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    return { midi: 0, ins: 3, fxCmd: "", fxVal: 0, kill: false };
  });

  const pu2Steps = roles.harmony.map((ev) => ({ ...ev, ins: 1 }));

  const song = createChipSong({
    sys: "nes",
    title: roles.title,
    bpm: roles.bpm,
    instruments,
    hwConfig: { dmcKit: "SUNSOFT-1BIT", metallicToms: Boolean(tp.drums.metallic) },
    channels: [
      { id: "PU1", role: "lead", steps: roles.lead.map((e) => ({ ...e, ins: 0 })) },
      { id: "PU2", role: "harmony", steps: pu2Steps },
      { id: "TRI", role: "bass", steps: roles.bass.map((e) => ({ ...e, ins: 2 })) },
      { id: "NOI", role: "drums", steps: noiSteps },
      { id: "DMC", role: "dpcm", steps: dpcmSteps },
    ],
  });
  song.timbreProfile = tp;
  return packFlatStepsToHierarchy(song);
}

/**
 * Compile a 5-channel LSDj-NES ChipSong into a 2A03 APU stream + playable UNROM .nes ROM.
 */
export function compileNesChipSong(chipSong, rolesHint = null) {
  const flat = flattenChipSong(chipSong);
  const totalSteps = flat[0].steps.length;
  const groove = chipSong.grooves?.[0] || [6, 6];
  const baseFrames = Math.max(4, Math.round((60 * 60) / (chipSong.bpm * 4)));
  const frames = [];

  const insList = chipSong.instruments?.length ? chipSong.instruments : createDefaultNesInstruments();
  const pu1Ins = insList[0] || createDefaultNesInstruments()[0];
  const pu2Ins = insList[1] || createDefaultNesInstruments()[1];
  const triIns = insList[2] || createDefaultNesInstruments()[2];
  const noiSnare = insList[3] || createDefaultNesInstruments()[3];
  const noiMetal = insList[4] || createDefaultNesInstruments()[4];
  const dmcIns = insList[5] || createDefaultNesInstruments()[5];

  const chState = {
    pu1: { midi: 0, tick: 0, active: false, arp: null, dutyOv: -1, tbl: -1, tblIdx: 0, sweepOv: -1, volOv: -1, vib: 0, retrig: 0 },
    pu2: { midi: 0, tick: 0, active: false, arp: null, dutyOv: -1, volOv: -1 },
    tri: { midi: 0, tick: 0, active: false, linOv: -1 },
    noi: { kind: null, tick: 0, active: false },
    dpcm: { active: false, tick: 0, midi: 36 },
  };
  const tables = Array.isArray(chipSong.tables) ? chipSong.tables : [];
  const grooves = Array.isArray(chipSong.grooves) && chipSong.grooves.length ? chipSong.grooves : [[6, 6]];
  let activeGrooveIdx = 0;

  const pu1Steps = flat[0].steps;
  const pu2Steps = flat[1].steps;
  const triSteps = flat[2].steps;
  const noiSteps = flat[3].steps;
  const dpcmSteps = flat[4]?.steps || Array.from({ length: totalSteps }, () => ({ midi: 0, ins: 5, kill: false }));

  for (let step = 0; step < totalSteps; step++) {
    for (let ch = 0; ch < 5; ch++) {
      const evG = flat[ch]?.steps?.[step];
      if (evG?.fxCmd === "G") activeGrooveIdx = clamp(evG.fxVal & 0x07, 0, grooves.length - 1);
    }
    const curGroove = grooves[activeGrooveIdx] || groove;
    const chord = rolesHint?.barChords?.[Math.floor(step / 16)] || { intervals: pu2Ins.arpIntervals || [0, 3, 7] };
    const swingRatio = (curGroove[step % curGroove.length] || 6) / 6;
    const stepFrames = Math.max(3, Math.round(baseFrames * swingRatio));

    for (let f = 0; f < stepFrames; f++) {
      const regs = new Uint8Array(24);
      let retrigger = 0;

      if (f === 0) {
        const e0 = pu1Steps[step];
        if (e0.kill || e0.fxCmd === "K") chState.pu1.active = false;
        else if (e0.midi > 0) {
          const pOff = e0.fxCmd === "P" ? (e0.fxVal > 127 ? e0.fxVal - 256 : e0.fxVal) : 0;
          const arp = e0.fxCmd === "C" && e0.fxVal > 0 ? [0, (e0.fxVal >> 4) & 0x0f, e0.fxVal & 0x0f] : null;
          chState.pu1 = {
            midi: clamp(e0.midi + pOff, 33, 96),
            tick: 0,
            active: true,
            arp,
            dutyOv: e0.fxCmd === "W" ? (e0.fxVal & 3) : -1,
            tbl: e0.fxCmd === "A" ? clamp(e0.fxVal & 0x0f, 0, Math.max(0, tables.length - 1)) : -1,
            tblIdx: 0,
            sweepOv: e0.fxCmd === "S" ? (e0.fxVal & 0xff) : -1,
            volOv: e0.fxCmd === "E" ? clamp(e0.fxVal & 0x0f, 0, 15) : -1,
            vib: e0.fxCmd === "V" ? Math.max(1, e0.fxVal & 0x0f) : 0,
            retrig: e0.fxCmd === "R" ? Math.max(2, e0.fxVal & 0x0f) : 0,
          };
          retrigger |= 1;
        }

        const e1 = pu2Steps[step];
        if (e1.kill || e1.fxCmd === "K") chState.pu2.active = false;
        else if (e1.midi > 0) {
          const pOff = e1.fxCmd === "P" ? (e1.fxVal > 127 ? e1.fxVal - 256 : e1.fxVal) : 0;
          const arp = e1.fxCmd === "C" && e1.fxVal > 0 ? [0, (e1.fxVal >> 4) & 0x0f, e1.fxVal & 0x0f] : null;
          chState.pu2 = {
            midi: clamp(e1.midi + pOff, 33, 96),
            tick: 0,
            active: true,
            arp,
            dutyOv: e1.fxCmd === "W" ? (e1.fxVal & 3) : -1,
            volOv: e1.fxCmd === "E" ? clamp(e1.fxVal & 0x0f, 0, 15) : -1,
          };
          retrigger |= 2;
        }

        const e2 = triSteps[step];
        if (e2.kill || e2.fxCmd === "K") chState.tri.active = false;
        else if (e2.midi > 0) {
          const pOff = e2.fxCmd === "P" ? (e2.fxVal > 127 ? e2.fxVal - 256 : e2.fxVal) : 0;
          chState.tri = { midi: clamp(e2.midi + pOff, 24, 72), tick: 0, active: true, linOv: e2.fxCmd === "L" ? (e2.fxVal & 0x7f) : -1 };
          retrigger |= 4;
        }

        const e3 = noiSteps[step];
        if (e3.kill || e3.fxCmd === "K") chState.noi.active = false;
        else if (e3.midi > 0) {
          const allowMetal = chipSong.hwConfig?.metallicToms !== false;
          const kind = e3.midi <= 50 ? "snare" : (allowMetal && (e3.midi <= 55 || e3.ins === 4)) ? "metal" : "hat";
          chState.noi = { kind, tick: 0, active: true };
          retrigger |= 8;
        }

        const e4 = dpcmSteps[step];
        if (e4.midi > 0) chState.dpcm = { active: true, tick: 0, midi: e4.midi };
      }

      regs[0x15] = 0x0f;

      // PU1: 60 Hz Duty-Cycle + Volume + Sweep + FX Arp/Table/Vib/Retrig
      if (chState.pu1.active) {
        if (chState.pu1.retrig > 0 && f > 0 && f % chState.pu1.retrig === 0) chState.pu1.tick = 0;
        const dTbl = pu1Ins.dutyTable || [pu1Ins.duty ?? 2];
        const vTbl = pu1Ins.volTable || [13, 11, 9, 7, 5];
        const duty = (chState.pu1.dutyOv >= 0 ? chState.pu1.dutyOv : dTbl[Math.min(chState.pu1.tick, dTbl.length - 1)]) & 3;
        let vol = (chState.pu1.volOv >= 0 ? chState.pu1.volOv : vTbl[Math.min(chState.pu1.tick, vTbl.length - 1)]) & 15;
        let semiOff = 0;
        if (chState.pu1.arp) {
          semiOff = chState.pu1.arp[Math.floor(chState.pu1.tick / 2) % chState.pu1.arp.length] || 0;
        } else if (chState.pu1.tbl >= 0 && tables[chState.pu1.tbl]?.rows?.length) {
          const rows = tables[chState.pu1.tbl].rows;
          const row = rows[chState.pu1.tblIdx % rows.length];
          chState.pu1.tblIdx++;
          if (row) {
            semiOff = row.tsp || 0;
            if (row.vol > 0) vol = clamp(row.vol, 0, 15);
          }
        }
        const vibDelta = chState.pu1.vib > 0 ? Math.round(Math.sin(chState.pu1.tick * 1.1) * chState.pu1.vib * 2) : 0;
        const timer = clamp(Math.round(1789773 / (16 * midiToHz(chState.pu1.midi + semiOff)) - 1) + vibDelta, 8, 2047);
        regs[0x00] = (duty << 6) | 0x30 | vol;
        regs[0x01] = chState.pu1.sweepOv >= 0 ? chState.pu1.sweepOv : (pu1Ins.sweep ?? 0x08);
        regs[0x02] = timer & 0xff;
        regs[0x03] = 0x08 | ((timer >> 8) & 0x07);
        chState.pu1.tick++;
      } else {
        regs[0x00] = 0x30;
      }

      // PU2: 60 Hz Arpeggio (only when explicit C FX or arpEnable=true) + Duty Table
      if (chState.pu2.active) {
        const dTbl = pu2Ins.dutyTable || [pu2Ins.duty ?? 1];
        const vTbl = pu2Ins.volTable || [11, 9, 7, 5];
        const duty = (chState.pu2.dutyOv >= 0 ? chState.pu2.dutyOv : dTbl[Math.min(chState.pu2.tick, dTbl.length - 1)]) & 3;
        const vol = (chState.pu2.volOv >= 0 ? chState.pu2.volOv : vTbl[Math.min(chState.pu2.tick, vTbl.length - 1)]) & 15;
        const doArp = Boolean(chState.pu2.arp) || pu2Ins.arpEnable === true;
        const intervals = chState.pu2.arp || chord.intervals;
        const arpOffset = doArp ? (intervals[Math.floor(chState.pu2.tick / 2) % intervals.length] || 0) : 0;
        const timer = clamp(Math.round(1789773 / (16 * midiToHz(chState.pu2.midi + (doArp && chState.pu2.tick >= 2 ? arpOffset : 0))) - 1), 8, 2047);
        regs[0x04] = (duty << 6) | 0x30 | vol;
        regs[0x05] = pu2Ins.sweep ?? 0x08;
        regs[0x06] = timer & 0xff;
        regs[0x07] = 0x08 | ((timer >> 8) & 0x07);
        chState.pu2.tick++;
      } else {
        regs[0x04] = 0x30;
      }

      // TRI: Linear-Counter Gated Bass
      if (chState.tri.active) {
        const timer = clamp(Math.round(1789773 / (32 * midiToHz(clamp(chState.tri.midi, 24, 72))) - 1), 4, 2047);
        const linVal = chState.tri.linOv >= 0 ? chState.tri.linOv : (triIns.linearCounter ?? 0xff);
        regs[0x08] = (triIns.gateLastFrame !== false && f === stepFrames - 1) ? 0x80 : linVal | 0x80;
        regs[0x0a] = timer & 0xff;
        regs[0x0b] = 0x08 | ((timer >> 8) & 0x07);
        chState.tri.tick++;
      } else {
        regs[0x08] = 0x80;
      }

      // NOI: 15-bit Snare/Hat + 93-step Metallic Tom
      if (chState.noi.active) {
        const ins = chState.noi.kind === "snare" ? noiSnare : chState.noi.kind === "metal" ? noiMetal : { metallic: false, periodTable: [1, 2], volTable: [9, 4, 0] };
        const vTbl = ins.volTable || [12, 8, 4, 0];
        if (chState.noi.tick < vTbl.length) {
          const vol = vTbl[chState.noi.tick] & 15;
          const pTbl = ins.periodTable || [4, 6, 8];
          const per = pTbl[Math.min(chState.noi.tick, pTbl.length - 1)] & 15;
          regs[0x0c] = 0x30 | vol;
          regs[0x0e] = (ins.metallic ? 0x80 : 0x00) | per;
          regs[0x0f] = 0x08;
          chState.noi.tick++;
        } else {
          chState.noi.active = false;
          regs[0x0c] = 0x30;
        }
      } else {
        regs[0x0c] = 0x30;
      }

      // DMC: Real 64-byte aligned 1-bit DPCM Sample Bank ($C000 Kick / $C140 Snare / $C280 Sunsoft Bass)
      if (chState.dpcm.active) {
        if (chState.dpcm.tick === 0) {
          const dm = chState.dpcm.midi || 36;
          // Map midi <= 38 -> Kick ($C000, $4012=0x00), 39..42 -> Snare ($C140, $4012=0x05), >42 -> pitch-mapped Sunsoft Bass ($C280, $4012=0x0A)
          const addrReg = dm <= 38 ? 0x00 : dm <= 42 ? 0x05 : 0x0a;
          const rateReg = dm <= 42 ? (dmcIns.dmcRate ?? 12) : clamp(10 + Math.round((dm - 43) / 3), 10, 15);
          regs[0x10] = rateReg & 0x0f;
          regs[0x12] = addrReg;
          regs[0x13] = 0x10; // 257-byte 1-bit DPCM sample
          regs[0x15] = 0x1f; // Enable DMC channel (bit 4) + PU1/PU2/TRI/NOI
        }
        const pop = dmcIns.dmcPop || [0x6c, 0x1c, 0x58, 0x28, 0x40];
        if (chState.dpcm.tick < pop.length) {
          regs[0x11] = pop[chState.dpcm.tick] & 0x7f;
          chState.dpcm.tick++;
        } else {
          chState.dpcm.active = false;
        }
      }

      frames.push({ regs, retrigger });
    }
  }

  // Group frames into self-contained 16-step bar patterns for native 6502 bytecode deduplication
  const barPatterns = [];
  const barKeyToId = new Map();
  const order = [];
  const barStarts = [];
  {
    let fCur = 0;
    for (let step = 0; step < totalSteps; step++) {
      if (step % 16 === 0) barStarts.push(fCur);
      const swingRatio = (groove[step % groove.length] || 6) / 6;
      fCur += Math.max(4, Math.round(baseFrames * swingRatio));
    }
    barStarts.push(frames.length);
  }
  for (let b = 0; b < barStarts.length - 1; b++) {
    const slice = frames.slice(barStarts[b], barStarts[b + 1]);
    if (!slice.length) continue;
    const rawBar = encodeNesApuFrames(slice, { allowDmc: true });
    // Replace trailing 0xFF with 0xFE (pattern RET opcode)
    const pat = new Uint8Array(rawBar.length);
    pat.set(rawBar);
    if (pat.length > 0 && pat[pat.length - 1] === 0xff) pat[pat.length - 1] = 0xfe;
    const key = Array.from(pat).join(",");
    let pid = barKeyToId.get(key);
    if (pid === undefined && barPatterns.length < 248) {
      pid = barPatterns.length;
      barKeyToId.set(key, pid);
      barPatterns.push(pat);
    }
    if (pid !== undefined) order.push(pid);
  }
  if (!barPatterns.length) {
    barPatterns.push(new Uint8Array([0x80, 0xfe]));
    order.push(0);
  }

  const apuStream = encodeNesApuFrames(frames, { allowDmc: true });
  const { nsf, bytecodeStats } = buildNesBytecodeNsf(order, barPatterns, chipSong.title, chipSong.hwConfig?.dpcmKit || null);
  const rom = buildNesInteractiveRom(chipSong.title, order, barPatterns, chipSong.hwConfig?.dpcmKit || null);
  return { rom, nsf, apuStream, bytecodeStats, chipSong };
}

/**
 * Delta-encode a floating-point waveform (-1..+1) into real 1-bit NES 2A03 DPCM bytes (LSB-first).
 */
function encode1BitDpcm(samples, byteCount = 257) {
  const out = new Uint8Array(byteCount);
  let level = 64; // 7-bit DAC center (0..127)
  for (let b = 0; b < byteCount; b++) {
    let byte = 0;
    for (let bit = 0; bit < 8; bit++) {
      const idx = b * 8 + bit;
      const target = clamp(Math.round(64 + (samples[idx] || 0) * 52), 4, 124);
      if (target >= level) {
        byte |= 1 << bit;
        level = Math.min(127, level + 2);
      } else {
        level = Math.max(0, level - 2);
      }
    }
    out[b] = byte;
  }
  return out;
}

function buildNesDpcmBank(dpcmKit = null) {
  // 3 real 1-bit DPCM samples, each 64-byte aligned in $C000..$C3BF (stride = 320 bytes = 5 * 64):
  //   $C000 ($4012=0x00): Punchy 2A03 Kick
  //   $C140 ($4012=0x05): Crisp 1-bit Snare
  //   $C280 ($4012=0x0A): Sunsoft Slap-Bass
  const bank = new Uint8Array(320 * 3);
  const n = 257 * 8;
  const resampleCustom = (arr) => {
    const out = new Float32Array(n);
    for (let i = 0; i < n; i++) {
      const idx = Math.floor((i / n) * arr.length) % arr.length;
      out[i] = clamp(Number(arr[idx]) || 0, -1, 1);
    }
    return out;
  };
  let kick;
  if (Array.isArray(dpcmKit?.kick) && dpcmKit.kick.length >= 8) {
    kick = resampleCustom(dpcmKit.kick);
  } else {
    const kickHz = clamp(Number(dpcmKit?.kickPitch) || 190, 90, 320);
    kick = new Float32Array(n);
    let ph = 0;
    for (let i = 0; i < n; i++) {
      const t = i / n;
      ph += (2 * Math.PI * (kickHz * Math.pow(0.18, t))) / 16760;
      kick[i] = Math.sin(ph) * Math.pow(1 - t, 1.35);
    }
  }
  let snare;
  if (Array.isArray(dpcmKit?.snare) && dpcmKit.snare.length >= 8) {
    snare = resampleCustom(dpcmKit.snare);
  } else {
    const grit = clamp(Number(dpcmKit?.snareNoise) || 0.65, 0.2, 1.0);
    snare = new Float32Array(n);
    let lfsr = 0xace1;
    for (let i = 0; i < n; i++) {
      const t = i / n;
      lfsr = (lfsr >> 1) ^ (-(lfsr & 1) & 0xb400);
      const noi = (lfsr & 1) ? 0.7 : -0.7;
      const body = Math.sin((2 * Math.PI * 210 * i) / 16760) * Math.pow(1 - t, 2.5);
      snare[i] = (noi * grit + body * 0.5) * Math.pow(1 - t, 1.4);
    }
  }
  let bass;
  if (Array.isArray(dpcmKit?.bass) && dpcmKit.bass.length >= 8) {
    bass = resampleCustom(dpcmKit.bass);
  } else {
    const f0 = clamp(Number(dpcmKit?.bassPitch) || 110, 55, 220);
    bass = new Float32Array(n);
    for (let i = 0; i < n; i++) {
      const t = i / n;
      const s1 = Math.sin((2 * Math.PI * f0 * i) / 24780);
      const s2 = Math.sin((2 * Math.PI * f0 * 2 * i) / 24780) * 0.45;
      const s3 = Math.sin((2 * Math.PI * f0 * 3 * i) / 24780) * 0.25 * Math.pow(1 - t, 2);
      bass[i] = clamp((s1 + s2 + s3) * (0.95 - t * 0.35), -1, 1);
    }
  }
  bank.set(encode1BitDpcm(kick, 257), 0);
  bank.set(encode1BitDpcm(snare, 257), 320);
  bank.set(encode1BitDpcm(bass, 257), 640);
  return bank;
}

/**
 * Build a genuine NES Sound Format 1.0 (.nsf) binary with a native 6502 Pattern-Call
 * Bytecode Sequencer VM at $8000 (Order Table -> Deduplicated Bar Patterns -> RET -> Infinite Loop)
 * AND a real 64-byte aligned 1-bit DPCM sample bank at $C000 ($C000 Kick / $C140 Snare / $C280 Sunsoft Bass).
 */
export function buildNesBytecodeNsf(order, barPatterns, title = "LSDJ-NES", dpcmKit = null) {
  const DPCM_ADDR = 0xc000;
  const asm = new Asm6502(0x8000);
  // Zero-page: $10/$11 = pat_ptr, $12 = wait_cnt, $13 = order_idx
  asm
    .label("init")
    .ldaImm(0x00)
    .staZp(0x12)
    .staZp(0x13)
    .ldaImm(0x1f)
    .staAbs(0x4015)
    .jsr("load_pat")
    .rts()

    .label("load_pat")
    .ldxZp(0x13)
    .ldaAbsX("order_tbl")
    .cmpImm(0xff)
    .bne("load_ok")
    .ldaImm(0x00)
    .staZp(0x13)
    .tax()
    .ldaAbsX("order_tbl")
    .label("load_ok")
    .tax()
    .ldaAbsX("pat_lo")
    .staZp(0x10)
    .ldaAbsX("pat_hi")
    .staZp(0x11)
    .rts()

    .label("play")
    .ldaZp(0x12)
    .beq("read_loop")
    .decZp(0x12)
    .rts()

    .label("read_loop")
    .ldyImm(0x00)
    .ldaIndY(0x10)
    .incZp(0x10)
    .bne("no_hi1")
    .incZp(0x11)
    .label("no_hi1")
    .cmpImm(0xfe) // Pattern RET -> advance order_idx & load next pattern
    .beq("pat_ret")
    .cmpImm(0x80) // Wait frames (A - 0x80 remaining after this frame)
    .bcs("do_wait")
    .tax()
    .ldaIndY(0x10)
    .incZp(0x10)
    .bne("no_hi2")
    .incZp(0x11)
    .label("no_hi2")
    .staAbsX(0x4000)
    .jmp("read_loop")

    .label("do_wait")
    .sec()
    .sbcImm(0x80)
    .staZp(0x12)
    .rts()

    .label("pat_ret")
    .incZp(0x13)
    .jsr("load_pat")
    .jmp("read_loop");

  // Emit Order Table (clamped to 254 entries + 0xFF loop sentinel)
  const clampedOrder = order.slice(0, 254);
  asm.label("order_tbl").data(clampedOrder).emit(0xff);

  // Determine how many unique patterns fit cleanly before $C000 DPCM bank
  const headerOverhead = asm.pc() - 0x8000 + barPatterns.length * 2 + 16;
  const maxPatBytes = DPCM_ADDR - 0x8000 - headerOverhead;
  const keptPats = [];
  let usedPatBytes = 0;
  for (let i = 0; i < barPatterns.length; i++) {
    const p = barPatterns[i];
    if (usedPatBytes + p.length > maxPatBytes) break;
    keptPats.push(p);
    usedPatBytes += p.length;
  }
  if (!keptPats.length) keptPats.push(new Uint8Array([0x80, 0xfe]));
  // Patch any out-of-range order refs cleanly if extreme song exceeded 16 KiB unique patterns
  for (let i = 0; i < clampedOrder.length; i++) {
    if (clampedOrder[i] >= keptPats.length) clampedOrder[i] = clampedOrder[i] % keptPats.length;
  }
  const orderPos = asm.labels.get("order_tbl") - 0x8000;
  for (let i = 0; i < clampedOrder.length; i++) asm.bytes[orderPos + i] = clampedOrder[i];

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

  // 128-byte NSF 1.0 header
  const header = new Uint8Array(128);
  header.set([0x4e, 0x45, 0x53, 0x4d, 0x1a], 0); // "NESM\x1A"
  header[5] = 1;
  header[6] = 1;
  header[7] = 1;
  header[8] = 0x00; header[9] = 0x80; // Load $8000
  header[10] = initAddr & 0xff; header[11] = (initAddr >> 8) & 0xff;
  header[12] = playAddr & 0xff; header[13] = (playAddr >> 8) & 0xff;
  const putStr = (off, s, max) => { for (let i = 0; i < Math.min(s.length, max); i++) header[off + i] = s.charCodeAt(i) & 0x7f; };
  putStr(0x0e, String(title || "LSDJ-NES").slice(0, 31), 31);
  putStr(0x2e, "LSDJ-NES 6502-VM", 31);
  putStr(0x4e, "2026 Chiptunes", 31);
  header[0x6e] = 0xff; header[0x6f] = 0x40; // NTSC 60 Hz
  header[0x78] = 0x1d; header[0x79] = 0x4e; // PAL 50 Hz
  header[0x7a] = 0;

  const dpcmBank = buildNesDpcmBank(dpcmKit);
  const dpcmOff = DPCM_ADDR - 0x8000;
  const payloadLen = dpcmOff + dpcmBank.length;
  const nsf = new Uint8Array(128 + payloadLen);
  nsf.set(header, 0);
  nsf.set(vmAndData, 128);
  nsf.set(dpcmBank, 128 + dpcmOff);
  return {
    nsf,
    bytecodeStats: {
      engine: "6502-bytecode-vm",
      orderLen: clampedOrder.length,
      uniquePatterns: keptPats.length,
      bytecodeBytes: vmAndData.length,
      dpcmBankBytes: dpcmBank.length,
    },
  };
}

export function buildNesInteractiveRom(title, order, barPatterns, dpcmKit = null) {
  // Genuine 40 KiB NROM-256 iNES cartridge (16B header + 32 KiB PRG + 8 KiB CHR font)
  // Boots directly on real NES hardware / Mesen / FCEUX:
  //   - Initializes PPU ($2000/$2001/$3F00 palette + $2000 nametable "LSDJ-NES" + title + channel grid)
  //   - Polls Controller 1 ($4016) every NMI: Start=Play/Stop, Up/Down=Cursor, A=Toggle Mute, B=Transpose
  //   - Runs the native 6502 Pattern-Call Bytecode VM + real $C000 1-bit DPCM bank inside NMI!
  const PRG_SIZE = 32768;
  const CHR_SIZE = 8192;
  const header = new Uint8Array(16);
  header.set([0x4e, 0x45, 0x53, 0x1a], 0); // "NES\x1a"
  header[4] = 2; // 2 x 16 KiB PRG = 32 KiB
  header[5] = 1; // 1 x 8 KiB CHR = 8 KiB
  header[6] = 0x01; // Mapper 0 (NROM), vertical mirroring
  header[7] = 0x00;

  const prg = new Uint8Array(PRG_SIZE);
  const chr = buildNesChrFont8k();
  const dpcmBank = buildNesDpcmBank(dpcmKit);
  const DPCM_OFF = 0x4000; // $C000 in CPU space ($8000 + $4000)

  // Screen text rows (32 cols wide ASCII matching CHR font indices)
  const cleanTitle = String(title || "LSDJ-NES").toUpperCase().replace(/[^A-Z0-9 #:/.-]/g, " ").slice(0, 22).padEnd(22, " ");
  const lines = [
    "  LSDJ-NES  2A03 5-CH TRACKER   ",
    `  SONG: ${cleanTitle}  `,
    "  ----------------------------- ",
    "  CH  MUTE  NOTE   REG          ",
    "  PU1 [O]   C-4    $4000-$4003  ",
    "  PU2 [O]   E-4    $4004-$4007  ",
    "  TRI [O]   C-2    $4008-$400B  ",
    "  NOI [O]   SNARE  $400C-$400F  ",
    "  DMC [O]   DPCM   $C000 BANK   ",
    "  ----------------------------- ",
    "  STA:PLAY A:MUTE B:DUTY LR:KEY ",
    "  U/D:CH SEL:RST  T=0  D=0      ",
  ];

  // Zero-page: $10/$11=pat_ptr, $12=wait_cnt, $13=order_idx, $14=playing(1/0), $15=mute_mask($1F),
  // $16=cursor(0..4), $17=joy_cur, $18=joy_prev, $19=str_lo, $1A=str_hi, $1B=tmp,
  // $1C=transpose(0..24, 12=0ST), $1D=duty_idx(0..3), $1E=dirty_ui, $1F=tmp_val
  const asm = new Asm6502(0x8000);
  asm
    .label("reset")
    .emit(0x78, 0xd8) // SEI, CLD
    .ldxImm(0xff).emit(0x9a) // TXS
    .ldaImm(0x00).staAbs(0x2000).staAbs(0x2001).staAbs(0x4010)
    // Wait 2 VBlanks for PPU warmup
    .label("vb1").emit(0x2c, 0x02, 0x20).bpl("vb1") // BIT $2002; BPL vb1
    .label("vb2").emit(0x2c, 0x02, 0x20).bpl("vb2")
    // Load palette ($3F00): dark navy bg, warm cream text, red accent
    .ldaAbs(0x2002)
    .ldaImm(0x3f).staAbs(0x2006).ldaImm(0x00).staAbs(0x2006)
    .ldxImm(0x00)
    .label("pal_loop")
    .ldaAbsX("palette").staAbs(0x2007).inx().cpxImm(16).bne("pal_loop")
    // Clear nametable $2000..$23FF to spaces (0x20)
    .ldaImm(0x20).staAbs(0x2006).ldaImm(0x00).staAbs(0x2006)
    .ldxImm(0x04).ldyImm(0x00).ldaImm(0x20)
    .label("clr_loop").staAbs(0x2007).iny().bne("clr_loop").dex().bne("clr_loop")
    // Write title & UI lines to nametable starting at row 4 ($2080)
    .ldaImm(0x20).staAbs(0x2006).ldaImm(0x80).staAbs(0x2006)
    .ldaImmLo("ui_text").staZp(0x19).ldaImmHi("ui_text").staZp(0x1a)
    .ldxImm(0x00)
    .label("txt_row")
    .ldyImm(0x00)
    .label("txt_col")
    .ldaIndY(0x19).beq("txt_done")
    .staAbs(0x2007).iny().bne("txt_col")
    .incZp(0x1a).jmp("txt_row")
    .label("txt_done")
    // Reset scroll & init audio/editor state
    .ldaImm(0x00).staAbs(0x2005).staAbs(0x2005)
    .staZp(0x12).staZp(0x13).staZp(0x16).staZp(0x18).staZp(0x1d)
    .ldaImm(0x0c).staZp(0x1c) // transpose = 12 (0 ST)
    .ldaImm(0x01).staZp(0x14).staZp(0x1e) // playing = 1, dirty_ui = 1
    .ldaImm(0x1f).staZp(0x15).staAbs(0x4015) // all 5 channels unmuted
    .jsr("load_pat")
    // Enable NMI ($80) + background rendering ($0A)
    .ldaImm(0x80).staAbs(0x2000)
    .ldaImm(0x0a).staAbs(0x2001)
    .label("forever").jmp("forever")

    .label("nmi")
    .pha().txa().pha().tya().pha()
    // Poll NES Controller 1 ($4016)
    .ldaImm(0x01).staAbs(0x4016).ldaImm(0x00).staAbs(0x4016)
    .staZp(0x17).ldxImm(0x08)
    .label("joy_loop")
    .ldaAbs(0x4016).lsrA().emit(0x26, 0x17) // ROL $17 (MSB=A, bit6=B, bit5=Sel, bit4=Start, bit3=Up, bit2=Down, bit1=Left, bit0=Right)
    .dex().bne("joy_loop")
    // Rising edge detect: pressed = joy_cur & ~joy_prev
    .ldaZp(0x18).emit(0x49, 0xff).emit(0x25, 0x17).staZp(0x1b) // EOR #$FF; AND $17; STA $1B
    .ldaZp(0x17).staZp(0x18)
    // Start (bit 4 = 0x10): toggle play/stop
    .ldaZp(0x1b).andImm(0x10).beq("chk_up")
    .ldaZp(0x14).emit(0x49, 0x01).staZp(0x14)
    .ldaImm(0x01).staZp(0x1e)
    .ldaZp(0x14).bne("chk_up").ldaImm(0x00).staAbs(0x4015)
    .label("chk_up")
    .ldaZp(0x1b).andImm(0x08).beq("chk_dn")
    .decZp(0x16).ldaImm(0x01).staZp(0x1e).ldaZp(0x16).bpl("chk_dn").ldaImm(0x04).staZp(0x16)
    .label("chk_dn")
    .ldaZp(0x1b).andImm(0x04).beq("chk_l")
    .incZp(0x16).ldaImm(0x01).staZp(0x1e).ldaZp(0x16).cmpImm(0x05).bcc("chk_l").ldaImm(0x00).staZp(0x16)
    .label("chk_l")
    .ldaZp(0x1b).andImm(0x02).beq("chk_r")
    .ldaZp(0x1c).beq("chk_r").decZp(0x1c).ldaImm(0x01).staZp(0x1e)
    .label("chk_r")
    .ldaZp(0x1b).andImm(0x01).beq("chk_a")
    .ldaZp(0x1c).cmpImm(24).bcs("chk_a").incZp(0x1c).ldaImm(0x01).staZp(0x1e)
    .label("chk_a")
    .ldaZp(0x1b).andImm(0x80).beq("chk_b")
    .ldxZp(0x16).ldaAbsX("ch_bits").emit(0x45, 0x15).staZp(0x15) // EOR $15
    .ldaImm(0x01).staZp(0x1e)
    .label("chk_b")
    .ldaZp(0x1b).andImm(0x40).beq("chk_sel")
    .incZp(0x1d).ldaZp(0x1d).andImm(0x03).staZp(0x1d)
    .ldaImm(0x01).staZp(0x1e)
    .label("chk_sel")
    .ldaZp(0x1b).andImm(0x20).beq("chk_ui")
    .ldaImm(0x00).staZp(0x12).staZp(0x13).jsr("load_pat")
    .label("chk_ui")
    .ldaZp(0x1e).beq("do_audio")
    .jsr("draw_ui")
    .ldaImm(0x00).staZp(0x1e)
    .label("do_audio")
    .ldaZp(0x14).beq("nmi_done")
    .ldaZp(0x15).staAbs(0x4015)
    .jsr("play")
    .label("nmi_done")
    .pla().tay().pla().tax().pla().emit(0x40) // RTI

    // Live PPU nametable refresh for cursor, mute flags, transpose & duty
    .label("draw_ui")
    .ldxImm(0x00)
    .label("du_loop")
    .ldaAbsX("row_hi").staAbs(0x2006)
    .ldaAbsX("row_lo").staAbs(0x2006)
    .emit(0xe4, 0x16).bne("du_sp") // CPX $16
    .ldaImm(0x3e).jmp("du_cur") // '>'
    .label("du_sp").ldaImm(0x20) // ' '
    .label("du_cur").staAbs(0x2007)
    .ldaAbsX("row_hi").staAbs(0x2006)
    .ldaAbsX("mute_lo").staAbs(0x2006)
    .ldaAbsX("ch_bits").emit(0x25, 0x15).bne("du_on")
    .ldaImm(0x2d).jmp("du_mwr") // '-'
    .label("du_on").ldaImm(0x4f) // 'O'
    .label("du_mwr").staAbs(0x2007)
    .inx().cpxImm(0x05).bne("du_loop")
    // Row 15 ($21F2 = transpose char, $21F7 = duty digit)
    .ldaImm(0x21).staAbs(0x2006).ldaImm(0xf2).staAbs(0x2006)
    .ldxZp(0x1c).ldaAbsX("tr_chars").staAbs(0x2007)
    .ldaImm(0x21).staAbs(0x2006).ldaImm(0xf7).staAbs(0x2006)
    .ldaZp(0x1d).clc().adcImm(0x30).staAbs(0x2007)
    .ldaImm(0x00).staAbs(0x2005).staAbs(0x2005)
    .rts()

    .label("load_pat")
    .ldxZp(0x13).ldaAbsX("order_tbl").cmpImm(0xff).bne("lp_ok")
    .ldaImm(0x00).staZp(0x13).tax().ldaAbsX("order_tbl")
    .label("lp_ok").tax().ldaAbsX("pat_lo").staZp(0x10).ldaAbsX("pat_hi").staZp(0x11).rts()

    .label("play")
    .ldaZp(0x12).beq("read_loop").decZp(0x12).rts()
    .label("read_loop")
    .ldyImm(0x00).ldaIndY(0x10).incZp(0x10).bne("nh1").incZp(0x11)
    .label("nh1").cmpImm(0xfe).beq("pat_ret").cmpImm(0x80).bcs("do_wait")
    .tax().ldaIndY(0x10).incZp(0x10).bne("nh2").incZp(0x11)
    .label("nh2")
    .cpxImm(0x15).bne("chk_d0")
    .emit(0x25, 0x15).jmp("do_wr")
    .label("chk_d0")
    .cpxImm(0x00).beq("apply_duty")
    .cpxImm(0x04).bne("chk_t0")
    .label("apply_duty")
    .ldyZp(0x1d).beq("do_wr")
    .andImm(0x3f).emit(0x19).word("duty_bits").jmp("do_wr") // ORA duty_bits,Y
    .label("chk_t0")
    .cpxImm(0x02).beq("apply_tr")
    .cpxImm(0x06).beq("apply_tr")
    .cpxImm(0x0a).bne("do_wr")
    .label("apply_tr")
    .ldyZp(0x1c).cpyImm(0x0c).beq("do_wr")
    .clc().emit(0x79).word("timer_off") // ADC timer_off,Y
    .label("do_wr").staAbsX(0x4000).jmp("read_loop")
    .label("do_wait").sec().sbcImm(0x80).staZp(0x12).rts()
    .label("pat_ret").incZp(0x13).jsr("load_pat").jmp("read_loop")

    .label("palette").data([0x0f, 0x30, 0x16, 0x2a, 0x0f, 0x30, 0x16, 0x2a, 0x0f, 0x30, 0x16, 0x2a, 0x0f, 0x30, 0x16, 0x2a])
    .label("ch_bits").data([0x01, 0x02, 0x04, 0x08, 0x10])
    .label("duty_bits").data([0x00, 0x40, 0x80, 0xc0])
    .label("timer_off").data(Array.from({ length: 25 }, (_, i) => ((12 - i) * 4) & 0xff))
    .label("tr_chars").data(Array.from("ABCDEFGHIJKL0MNOPQRSTUVWX", (c) => c.charCodeAt(0)))
    .label("row_hi").data([0x21, 0x21, 0x21, 0x21, 0x21])
    .label("row_lo").data([0x01, 0x21, 0x41, 0x61, 0x81])
    .label("mute_lo").data([0x07, 0x27, 0x47, 0x67, 0x87])
    .label("ui_text");
  for (const ln of lines) {
    for (let i = 0; i < 32; i++) asm.emit(ln.charCodeAt(i) & 0x7f);
  }
  asm.emit(0x00);

  const clampedOrder = order.slice(0, 254);
  asm.label("order_tbl").data(clampedOrder).emit(0xff);
  const maxPatBytes = DPCM_OFF - (asm.pc() - 0x8000) - barPatterns.length * 2 - 32;
  const keptPats = [];
  let used = 0;
  for (let i = 0; i < barPatterns.length; i++) {
    if (used + barPatterns[i].length > maxPatBytes) break;
    keptPats.push(barPatterns[i]);
    used += barPatterns[i].length;
  }
  if (!keptPats.length) keptPats.push(new Uint8Array([0x80, 0xfe]));
  const ordPos = asm.labels.get("order_tbl") - 0x8000;
  for (let i = 0; i < clampedOrder.length; i++) {
    if (clampedOrder[i] >= keptPats.length) clampedOrder[i] = clampedOrder[i] % keptPats.length;
    asm.bytes[ordPos + i] = clampedOrder[i];
  }
  asm.label("pat_lo");
  for (let i = 0; i < keptPats.length; i++) asm.lo(`pat_${i}`);
  asm.label("pat_hi");
  for (let i = 0; i < keptPats.length; i++) asm.hi(`pat_${i}`);
  for (let i = 0; i < keptPats.length; i++) asm.label(`pat_${i}`).data(keptPats[i]);

  const { bytes: code, labels } = asm.assemble();
  prg.set(code, 0);
  prg.set(dpcmBank, DPCM_OFF);
  const nmiAddr = labels.get("nmi");
  const resetAddr = labels.get("reset");
  // Hardware 6502 interrupt vectors at $FFFA-$FFFF (PRG offsets $7FFA-$7FFF)
  prg[0x7ffa] = nmiAddr & 0xff; prg[0x7ffb] = (nmiAddr >> 8) & 0xff;
  prg[0x7ffc] = resetAddr & 0xff; prg[0x7ffd] = (resetAddr >> 8) & 0xff;
  prg[0x7ffe] = resetAddr & 0xff; prg[0x7fff] = (resetAddr >> 8) & 0xff;

  const rom = new Uint8Array(16 + PRG_SIZE + CHR_SIZE);
  rom.set(header, 0);
  rom.set(prg, 16);
  rom.set(chr, 16 + PRG_SIZE);
  return rom;
}

export function buildNesNsf(apuStream, title = "LSDJ-NES") {
  const pat = new Uint8Array(apuStream.length);
  pat.set(apuStream);
  if (pat.length > 0 && pat[pat.length - 1] === 0xff) pat[pat.length - 1] = 0xfe;
  return buildNesBytecodeNsf([0], [pat], title).nsf;
}

export function buildNativeNesFromDecodedLsdj(source, opts = {}) {
  const roles = extractMusicalRoles(source);
  if (opts.title) roles.title = opts.title;
  const chipSong = arrangeRolesToNesSong(roles);
  return compileNesChipSong(chipSong, roles);
}
