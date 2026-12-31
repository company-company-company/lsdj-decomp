// Native 4-Channel LSDj-GB Engine (src/chips/lsdj-gb.js)
// Built for the original 1989 Nintendo Game Boy DMG-01 APU:
//   - PU1: Pulse 1 with 12.5/25/50/75% Duty Cycle, Volume Envelope, and CH1 Hardware Sweep ($FF10 NR10)
//   - PU2: Pulse 2 with 60 Hz Chord Arpeggio & Duty Tables
//   - WAV: 4-bit 32-sample Programmable Wave RAM Bass/Synth ($FF30-$FF3F) with 5 iconic presets
//   - NOI: 15-bit White Noise & 7-bit Metallic LFSR Percussion ($FF22 NR43)
// Exports bit-exact GBST (for instant 0ms live DMG AudioWorklet playback) + bootable .gb & .pocket cartridges.

import lsdjRomMod from "../lsdj-rom.js";
import {
  createChipSong,
  extractMusicalRoles,
  flattenChipSong,
  packFlatStepsToHierarchy,
  normalizeTimbreProfile,
  midiToHz,
  clamp,
} from "./tracker-core.js";

const buildCartridge = lsdjRomMod?.buildCartridge || globalThis.CT_LSDJ_ROM?.buildCartridge;

export const GB_WAVE_PRESETS = {
  sub: [0x8a, 0xcd, 0xef, 0xff, 0xff, 0xed, 0xcb, 0xa8, 0x64, 0x32, 0x10, 0x00, 0x01, 0x23, 0x46, 0x78],
  saw: [0x00, 0x11, 0x22, 0x34, 0x45, 0x66, 0x78, 0x89, 0xaa, 0xbc, 0xcd, 0xde, 0xef, 0xfe, 0xb7, 0x31],
  acid: [0xff, 0xec, 0x96, 0x31, 0x02, 0x6b, 0xfe, 0xa5, 0x10, 0x03, 0x8d, 0xfc, 0x73, 0x10, 0x25, 0x9d],
  organ: [0x8c, 0xfe, 0xba, 0xcf, 0xfc, 0x84, 0x10, 0x25, 0x64, 0x10, 0x15, 0x9c, 0xdb, 0x85, 0x46, 0x88],
  bit: [0xff, 0xff, 0x00, 0x00, 0xff, 0x00, 0xff, 0xf0, 0x00, 0xff, 0x00, 0x00, 0xf0, 0xf0, 0x0f, 0x00],
};

export function createDefaultGbInstruments() {
  return [
    { id: 0, name: "PU1 LEAD", channel: "PU1", duty: 2, env: 0xd2, sweep: 0x00 },
    { id: 1, name: "PU2 ARP", channel: "PU2", duty: 1, env: 0xa2, arpIntervals: [0, 3, 7], arpEnable: true },
    { id: 2, name: "WAV BASS", channel: "WAV", wavePreset: "acid", waveVol: 1 },
    { id: 3, name: "NOI KIT", channel: "NOI", metallic: false },
  ];
}

export function createDefaultGbSong() {
  const pu1Bar = [62, 0, 65, 0, 69, 0, 67, 65, 62, 0, 60, 0, 62, 0, 69, 0];
  const pu1Bar2 = [74, 0, 72, 0, 69, 0, 67, 65, 64, 0, 67, 0, 69, 0, 0, 0];
  const pu2Bar = [57, 0, 0, 0, 57, 0, 0, 0, 53, 0, 0, 0, 55, 0, 0, 0];
  const wavBar = [38, 38, 50, 38, 38, 50, 38, 45, 34, 34, 46, 34, 36, 36, 48, 36];
  const noiBar = [36, 0, 60, 0, 48, 0, 60, 0, 36, 0, 60, 0, 48, 0, 60, 52];

  const mk = (arr, ins) =>
    Array.from({ length: 64 }, (_, i) => {
      const n = (i >= 16 && i < 32 && arr === pu1Bar ? pu1Bar2 : arr)[i % 16];
      return { midi: n, ins, fxCmd: "", fxVal: 0, kill: false };
    });

  const song = createChipSong({
    sys: "gb",
    title: "DMG GROOVE",
    bpm: 136,
    instruments: createDefaultGbInstruments(),
    hwConfig: {
      wavePreset: "acid",
      ch1Sweep: false,
      metallicNoise: false,
    },
    channels: [
      { id: "PU1", role: "lead", steps: mk(pu1Bar, 0) },
      { id: "PU2", role: "harmony", steps: mk(pu2Bar, 1) },
      { id: "WAV", role: "bass", steps: mk(wavBar, 2) },
      { id: "NOI", role: "drums", steps: mk(noiBar, 3) },
    ],
  });
  return packFlatStepsToHierarchy(song);
}

export function arrangeRolesToGbSong(roles) {
  const tp = normalizeTimbreProfile(roles.timbreProfile);
  const envFor = (style, volHi) =>
    style === "pluck" ? ((volHi << 4) | 0x02) : style === "sustain" ? ((volHi << 4) | 0x06) : ((volHi << 4) | 0x03);
  const instruments = createDefaultGbInstruments().map((ins) => ({ ...ins }));
  instruments[0].duty = tp.lead.duty;
  instruments[0].env = envFor(tp.lead.envStyle, 0x0d);
  instruments[1].duty = tp.harmony.duty;
  instruments[1].env = envFor(tp.harmony.envStyle, 0x0a);
  instruments[1].arpEnable = Boolean(tp.harmony.isArp);
  instruments[2].wavePreset = tp.bass.waveStyle || "sub";
  instruments[3].metallic = Boolean(tp.drums.metallic);

  const noiSteps = roles.drumHits.map((hit, step) => {
    if (hit?.kind === "kick") return { midi: 36, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "snare") return { midi: 48, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "metal") return { midi: 52, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    if (hit?.kind === "hat") return { midi: 60, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    return roles.drums?.[step] ? { ...roles.drums[step], ins: 3 } : { midi: 0, ins: 3, fxCmd: "", fxVal: 0, kill: false };
  });

  const song = createChipSong({
    sys: "gb",
    title: roles.title,
    bpm: roles.bpm,
    instruments,
    hwConfig: { wavePreset: tp.bass.waveStyle || "sub", ch1Sweep: false, metallicNoise: Boolean(tp.drums.metallic) },
    channels: [
      { id: "PU1", role: "lead", steps: roles.lead.map((e) => ({ ...e, ins: 0 })) },
      { id: "PU2", role: "harmony", steps: roles.harmony.map((e) => ({ ...e, ins: 1 })) },
      { id: "WAV", role: "bass", steps: roles.bass.map((e) => ({ ...e, ins: 2 })) },
      { id: "NOI", role: "drums", steps: noiSteps },
    ],
  });
  song.timbreProfile = tp;
  return packFlatStepsToHierarchy(song);
}

export function compileGbChipSong(chipSong) {
  const flat = flattenChipSong(chipSong);
  const totalSteps = Math.max(16, flat[0].steps.length);
  const groove = chipSong.grooves?.[0] || [6, 6];
  const baseFrames = Math.max(4, Math.round((60 * 60) / ((chipSong.bpm || 128) * 4)));
  const tickHz = 59.7275;
  const cyclesPerTick = 4194304 / tickHz;
  const insList = chipSong.instruments?.length >= 4 ? chipSong.instruments : createDefaultGbInstruments();
  const hw = chipSong.hwConfig || { wavePreset: "acid", ch1Sweep: false, metallicNoise: false };
  const tables = Array.isArray(chipSong.tables) ? chipSong.tables : [];
  const grooves = Array.isArray(chipSong.grooves) && chipSong.grooves.length ? chipSong.grooves : [[6, 6]];

  const events = [];
  const wr = (tick, reg, val) => events.push([tick, reg & 0xff, val & 0xff]);

  wr(0, 0x26, 0x80); // APU power on
  wr(0, 0x24, 0x77); // Master volume max L+R
  wr(0, 0x25, 0xff); // All 4 channels L+R

  const presetKey = hw.wavePreset || insList[2]?.wavePreset || "acid";
  let waveBytes = GB_WAVE_PRESETS[presetKey] || GB_WAVE_PRESETS.acid;
  if (Array.isArray(hw.customWave) && hw.customWave.length === 32) {
    waveBytes = Array.from({ length: 16 }, (_, i) => ((clamp(hw.customWave[i * 2] | 0, 0, 15) << 4) | clamp(hw.customWave[i * 2 + 1] | 0, 0, 15)));
  }
  wr(0, 0x1a, 0x00);
  for (let i = 0; i < 16; i++) wr(0, 0x30 + i, waveBytes[i]);
  wr(0, 0x1a, 0x80);

  const puFreq = (midi) => clamp(Math.round(2048 - 131072 / midiToHz(midi)), 0, 2046);
  const wavFreq = (midi) => clamp(Math.round(2048 - 65536 / midiToHz(midi)), 0, 2046);

  let curTick = 0;
  let activeGrooveIdx = 0;
  let pu1ActiveMidi = 0;
  let pu2ActiveMidi = 0;
  let pu1Arp = null;
  let pu2Arp = null;
  let pu1Tbl = -1;
  let pu1TblIdx = 0;
  let pu1VibDepth = 0;
  let pu1Retrig = 0;

  for (let s = 0; s < totalSteps; s++) {
    for (let ch = 0; ch < 4; ch++) {
      const evG = flat[ch]?.steps?.[s];
      if (evG?.fxCmd === "G") activeGrooveIdx = clamp(evG.fxVal & 0x07, 0, grooves.length - 1);
    }
    const groove = grooves[activeGrooveIdx] || [6, 6];
    const swingRatio = (groove[s % groove.length] || 6) / 6;
    const stepFrames = Math.max(3, Math.round(baseFrames * swingRatio));

    for (let f = 0; f < stepFrames; f++) {
      const tk = curTick;
      if (f === 0) {
        // CH1: PU1 Lead
        const e0 = flat[0].steps[s];
        const i0 = insList[clamp(e0.ins || 0, 0, insList.length - 1)] || insList[0];
        if (e0.fxCmd === "O") wr(tk, 0x25, e0.fxVal & 0xff); // NR51 stereo pan
        if (e0.kill || e0.fxCmd === "K") {
          wr(tk, 0x12, 0x00);
          pu1ActiveMidi = 0;
          pu1Arp = null;
          pu1Tbl = -1;
          pu1VibDepth = 0;
          pu1Retrig = 0;
        } else if (e0.midi > 0) {
          const pitchOff = e0.fxCmd === "P" ? (e0.fxVal > 127 ? e0.fxVal - 256 : e0.fxVal) : 0;
          const m = clamp(e0.midi + pitchOff, 36, 96);
          const duty = (e0.fxCmd === "W" ? e0.fxVal : (i0.duty ?? 2)) & 3;
          const sweep = e0.fxCmd === "S" ? (e0.fxVal & 0x7f) : (hw.ch1Sweep ? 0x1a : (i0.sweep ?? 0x00));
          const env = e0.fxCmd === "E" ? (e0.fxVal & 0xff) : (i0.env ?? 0xd2);
          const freq = puFreq(m);
          wr(tk, 0x10, sweep);
          wr(tk, 0x11, duty << 6);
          wr(tk, 0x12, env);
          wr(tk, 0x13, freq & 0xff);
          wr(tk, 0x14, 0x80 | ((freq >> 8) & 0x07));
          pu1ActiveMidi = m;
          pu1Arp = e0.fxCmd === "C" && e0.fxVal > 0 ? [0, (e0.fxVal >> 4) & 0x0f, e0.fxVal & 0x0f] : null;
          pu1Tbl = e0.fxCmd === "A" ? clamp(e0.fxVal & 0x0f, 0, Math.max(0, tables.length - 1)) : -1;
          pu1TblIdx = 0;
          pu1VibDepth = e0.fxCmd === "V" ? Math.max(1, e0.fxVal & 0x0f) : 0;
          pu1Retrig = e0.fxCmd === "R" ? Math.max(2, e0.fxVal & 0x0f) : 0;
        }

        // CH2: PU2 Harmony / Chord Arp
        const e1 = flat[1].steps[s];
        const i1 = insList[clamp(e1.ins || 1, 0, insList.length - 1)] || insList[1];
        if (e1.kill || e1.fxCmd === "K") {
          wr(tk, 0x17, 0x00);
          pu2ActiveMidi = 0;
          pu2Arp = null;
        } else if (e1.midi > 0) {
          const pitchOff = e1.fxCmd === "P" ? (e1.fxVal > 127 ? e1.fxVal - 256 : e1.fxVal) : 0;
          const m = clamp(e1.midi + pitchOff, 36, 92);
          const duty = (e1.fxCmd === "W" ? e1.fxVal : (i1.duty ?? 1)) & 3;
          const env = e1.fxCmd === "E" ? (e1.fxVal & 0xff) : (i1.env ?? 0xa2);
          const freq = puFreq(m);
          wr(tk, 0x16, duty << 6);
          wr(tk, 0x17, env);
          wr(tk, 0x18, freq & 0xff);
          wr(tk, 0x19, 0x80 | ((freq >> 8) & 0x07));
          pu2ActiveMidi = m;
          pu2Arp = e1.fxCmd === "C" && e1.fxVal > 0
            ? [0, (e1.fxVal >> 4) & 0x0f, e1.fxVal & 0x0f]
            : (i1.arpEnable === true ? (i1.arpIntervals || [0, 3, 7]) : null);
        }

        // CH3: WAV Bass
        const e2 = flat[2].steps[s];
        const i2 = insList[clamp(e2.ins || 2, 0, insList.length - 1)] || insList[2];
        if (e2.kill || e2.fxCmd === "K") {
          wr(tk, 0x1c, 0x00);
        } else if (e2.midi > 0) {
          const pitchOff = e2.fxCmd === "P" ? (e2.fxVal > 127 ? e2.fxVal - 256 : e2.fxVal) : 0;
          const m = clamp(e2.midi + pitchOff, 28, 72);
          const freq = wavFreq(m);
          const wv = e2.fxCmd === "E" ? clamp(e2.fxVal & 3, 1, 3) : clamp(i2.waveVol ?? 1, 1, 3);
          wr(tk, 0x1c, wv << 5);
          wr(tk, 0x1d, freq & 0xff);
          wr(tk, 0x1e, 0x80 | ((freq >> 8) & 0x07));
        }

        // CH4: NOI Percussion
        const e3 = flat[3].steps[s];
        const i3 = insList[clamp(e3.ins || 3, 0, insList.length - 1)] || insList[3];
        if (e3.kill || e3.fxCmd === "K") {
          wr(tk, 0x21, 0x00);
        } else if (e3.midi > 0) {
          const metalBit = (hw.metallicNoise || i3?.metallic) ? 0x08 : 0x00;
          if (e3.midi <= 40) {
            wr(tk, 0x20, 0x20);
            wr(tk, 0x21, 0xd1);
            wr(tk, 0x22, 0x65 | metalBit);
            wr(tk, 0x23, 0x80);
          } else if (e3.midi <= 54) {
            wr(tk, 0x20, 0x18);
            wr(tk, 0x21, 0xe2);
            wr(tk, 0x22, 0x33 | metalBit);
            wr(tk, 0x23, 0x80);
          } else {
            wr(tk, 0x20, 0x30);
            wr(tk, 0x21, 0x81);
            wr(tk, 0x22, 0x11 | metalBit);
            wr(tk, 0x23, 0x80);
          }
        }
      } else {
        // 60 Hz Arpeggio, Table 00..0F, Vibrato & Retrigger
        if (pu1ActiveMidi > 0 && pu1Retrig > 0 && f % pu1Retrig === 0) {
          const freq = puFreq(pu1ActiveMidi);
          wr(tk, 0x14, 0x80 | ((freq >> 8) & 0x07));
        }
        if (pu1ActiveMidi > 0 && pu1Arp) {
          const semi = pu1Arp[Math.floor(f / 2) % pu1Arp.length] || 0;
          const freq = puFreq(clamp(pu1ActiveMidi + semi, 36, 96));
          wr(tk, 0x13, freq & 0xff);
          wr(tk, 0x14, (freq >> 8) & 0x07);
        } else if (pu1ActiveMidi > 0 && pu1Tbl >= 0 && tables[pu1Tbl]?.rows?.length) {
          const rows = tables[pu1Tbl].rows;
          const row = rows[pu1TblIdx % rows.length];
          pu1TblIdx++;
          if (row) {
            if (row.tsp) {
              const freq = puFreq(clamp(pu1ActiveMidi + row.tsp, 36, 96));
              wr(tk, 0x13, freq & 0xff);
              wr(tk, 0x14, (freq >> 8) & 0x07);
            }
            if (row.vol > 0) wr(tk, 0x12, (clamp(row.vol, 0, 15) << 4) | 0x02);
          }
        } else if (pu1ActiveMidi > 0 && pu1VibDepth > 0) {
          const delta = Math.round(Math.sin(f * 1.1) * pu1VibDepth * 2);
          const freq = clamp(puFreq(pu1ActiveMidi) + delta, 0, 2046);
          wr(tk, 0x13, freq & 0xff);
          wr(tk, 0x14, (freq >> 8) & 0x07);
        }
        if (pu2ActiveMidi > 0 && pu2Arp && f % 2 === 0) {
          const semi = pu2Arp[Math.floor(f / 2) % pu2Arp.length] || 0;
          const freq = puFreq(clamp(pu2ActiveMidi + semi, 36, 96));
          wr(tk, 0x18, freq & 0xff);
          wr(tk, 0x19, (freq >> 8) & 0x07);
        }
      }
      curTick++;
    }
  }

  // Silence cleanly at end
  wr(curTick, 0x12, 0x00);
  wr(curTick, 0x17, 0x00);
  wr(curTick, 0x1c, 0x00);
  wr(curTick, 0x21, 0x00);
  const totalTicks = curTick + 1;

  const gbst = new Uint8Array(20 + events.length * 8);
  gbst[0] = 0x47; gbst[1] = 0x42; gbst[2] = 0x53; gbst[3] = 0x54; // "GBST"
  const dv = new DataView(gbst.buffer);
  dv.setFloat64(4, tickHz, true);
  dv.setUint32(12, totalTicks, true);
  dv.setUint32(16, events.length, true);
  for (let i = 0; i < events.length; i++) {
    const o = 20 + i * 8;
    dv.setUint32(o, events[i][0], true);
    gbst[o + 4] = events[i][1];
    gbst[o + 5] = events[i][2];
  }

  const romEvents = events.map(([tk, reg, val]) => ({
    tCycle: Math.round(tk * cyclesPerTick),
    reg,
    val,
  }));
  const title = (chipSong.title || "DMG GROOVE").slice(0, 24);
  const rom = buildCartridge
    ? buildCartridge([{ title, artist: "LSDJ-GB 4CH", events: romEvents, maxFrames: totalTicks }], { pocket: false })
    : gbst;
  const pocket = buildCartridge
    ? buildCartridge([{ title, artist: "LSDJ-GB 4CH", events: romEvents, maxFrames: totalTicks }], { pocket: true })
    : gbst;

  return { rom, pocket, gbst, chipSong };
}
