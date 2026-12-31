// Shared LSDj-Paradigm Core Model (src/chips/tracker-core.js)
// Authentic hierarchical LSDj structure shared across all 5 consoles:
//   Song (rows x native channels) -> Chains (16 phrase+transpose slots) -> Phrases (16 steps)
//   -> Instruments (100% chip-native silicon parameters) -> 60 Hz Tables -> Grooves
// Plus non-destructive bidirectional role-based adaptation between ANY two consoles.

export const NOTE_NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];

export function midiToHz(midi) {
  return 440 * Math.pow(2, (midi - 69) / 12);
}

export function hzToMidi(hz) {
  if (!hz || hz < 20 || hz > 12000) return 0;
  return clamp(Math.round(69 + 12 * Math.log2(hz / 440)), 24, 96);
}

export function defaultTimbreProfile() {
  return {
    lead: { duty: 2, envStyle: "medium", waveStyle: "pulse" },
    harmony: { duty: 1, envStyle: "medium", waveStyle: "pulse", isArp: false },
    bass: { waveStyle: "sub", envStyle: "sustain" },
    drums: { metallic: false },
  };
}

export function normalizeTimbreProfile(tp, fallback = defaultTimbreProfile()) {
  const f = fallback || defaultTimbreProfile();
  const normEnv = (v, def) => (v === "pluck" || v === "sustain" || v === "medium" ? v : def);
  const normWave = (v, def) => (v === "sub" || v === "saw" || v === "acid" ? v : def);
  const normLeadWave = (v, def) => (v === "pulse" || v === "saw" || v === "fm" ? v : def);
  return {
    lead: {
      duty: clamp(Number.isFinite(tp?.lead?.duty) ? (tp.lead.duty | 0) : f.lead.duty, 0, 3),
      envStyle: normEnv(tp?.lead?.envStyle, f.lead.envStyle),
      waveStyle: normLeadWave(tp?.lead?.waveStyle, f.lead.waveStyle),
    },
    harmony: {
      duty: clamp(Number.isFinite(tp?.harmony?.duty) ? (tp.harmony.duty | 0) : f.harmony.duty, 0, 3),
      envStyle: normEnv(tp?.harmony?.envStyle, f.harmony.envStyle),
      waveStyle: normLeadWave(tp?.harmony?.waveStyle, f.harmony.waveStyle),
      isArp: Boolean(tp?.harmony?.isArp ?? f.harmony.isArp),
    },
    bass: {
      waveStyle: normWave(tp?.bass?.waveStyle, f.bass.waveStyle),
      envStyle: normEnv(tp?.bass?.envStyle, f.bass.envStyle),
    },
    drums: {
      metallic: Boolean(tp?.drums?.metallic ?? f.drums.metallic),
    },
  };
}

export function classifyWaveRoughness(waveBytes16) {
  if (!waveBytes16 || waveBytes16.length < 16) return "sub";
  const samples = new Array(32);
  for (let i = 0; i < 16; i++) {
    const b = waveBytes16[i] & 0xff;
    samples[i * 2] = (b >> 4) & 0x0f;
    samples[i * 2 + 1] = b & 0x0f;
  }
  let diffSum = 0;
  for (let i = 0; i < 31; i++) diffSum += Math.abs(samples[i + 1] - samples[i]);
  diffSum += Math.abs(samples[0] - samples[31]);
  const meanDiff = diffSum / 32;
  if (meanDiff < 2.6) return "sub";
  if (meanDiff <= 5.2) return "saw";
  return "acid";
}

function classifyGbEnvDecay(nrx2) {
  const step = nrx2 & 0x07;
  if (step === 1 || step === 2) return "pluck";
  if (step === 0 || step >= 5) return "sustain";
  return "medium";
}

function classifyGbNoiseByte(nr43) {
  if (nr43 & 0x08) return { kind: "metal", midi: 52 };
  const shift = (nr43 >> 4) & 0x0f;
  if (shift >= 6) return { kind: "kick", midi: 36 };
  if (shift >= 3) return { kind: "snare", midi: 48 };
  return { kind: "hat", midi: 60 };
}

function modeOfCounts(counts, fallback) {
  let bestKey = fallback;
  let bestCount = -1;
  for (const [k, v] of counts.entries()) {
    if (v > bestCount) {
      bestCount = v;
      bestKey = k;
    }
  }
  return bestKey;
}

export function estimateStepTicks(onsetTicks, tickHz, fallbackBpm = 128, trustBpm = false) {
  const safeFallback = clamp(Math.round(fallbackBpm || 128), 75, 200);
  const hz = tickHz > 0 ? tickHz : 59.7275;
  if (trustBpm || !Array.isArray(onsetTicks) || onsetTicks.length < 8) {
    return {
      bpm: safeFallback,
      ticksPerStep: (hz * 60) / (safeFallback * 4),
    };
  }
  const sorted = Array.from(new Set(onsetTicks.map((t) => Math.round(t)).filter((t) => t >= 0))).sort((a, b) => a - b);
  const deltas = [];
  for (let i = 1; i < sorted.length; i++) {
    const d = sorted[i] - sorted[i - 1];
    if (d >= 2 && d <= 24) deltas.push(d);
  }
  if (deltas.length < 6) {
    return {
      bpm: safeFallback,
      ticksPerStep: (hz * 60) / (safeFallback * 4),
    };
  }
  let bestCand = 6;
  let bestScore = -1;
  for (let cand = 3; cand <= 12; cand += 0.5) {
    let score = 0;
    for (let i = 0; i < deltas.length; i++) {
      const delta = deltas[i];
      if (Math.abs(delta - cand) <= 0.45) score += 1.0;
      else if (Math.abs(delta - cand * 2) <= 0.55) score += 0.72;
      else if (Math.abs(delta - cand * 3) <= 0.65) score += 0.48;
      else if (Math.abs(delta - cand * 4) <= 0.75) score += 0.55;
    }
    if (score > bestScore + 1e-6) {
      bestScore = score;
      bestCand = cand;
    }
  }
  const bpm = clamp(Math.round((hz * 60) / (bestCand * 4)), 75, 200);
  return {
    bpm,
    ticksPerStep: (hz * 60) / (bpm * 4),
  };
}

/**
 * Pure zero-dependency client/server decoder from a Game Boy hardware APU trace (.gbst)
 * into a 4-channel quantized musical timeline ready for adaptChipSong() on NES/GEN/SID/SMS.
 * Tick-commits register writes so NR33/NR34 never desync, infers real tempo when untrusted,
 * and measures real source timbre into timbreProfile.
 */
export function decodeGbstToTimeline(gbstBytes, { title = "GB SONG", bpm = 128, maxBars = 48, trustBpm = false } = {}) {
  const bytes = gbstBytes instanceof Uint8Array ? gbstBytes : new Uint8Array(gbstBytes);
  const validHeader =
    bytes.length >= 20 &&
    bytes[0] === 0x47 &&
    bytes[1] === 0x42 &&
    bytes[2] === 0x53 &&
    bytes[3] === 0x54;
  const dv = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const tickHz = validHeader ? (dv.getFloat64(4, true) || 59.7275) : 59.7275;
  const totalTicks = validHeader ? (dv.getUint32(12, true) || 0) : 0;
  const nEvents = validHeader ? Math.min(dv.getUint32(16, true) || 0, Math.floor((bytes.length - 20) / 8)) : 0;

  // Pass 1: commit events per tick so multi-register note writes resolve atomically
  const reg = new Uint8Array(0x40);
  const waveRam = new Uint8Array(16);
  let waveWritten = false;
  const commits = [];
  const onsetTicks = [];

  const flushTick = (tick, flags) => {
    const rec = {
      tick,
      pu1Trig: flags.pu1Trig,
      pu1PitchChg: flags.pu1PitchChg,
      pu1EnvZero: flags.pu1EnvZero,
      pu1Duty: (reg[0x11] >> 6) & 3,
      pu1Env: reg[0x12],
      pu1Per: reg[0x13] | ((reg[0x14] & 7) << 8),
      pu2Trig: flags.pu2Trig,
      pu2PitchChg: flags.pu2PitchChg,
      pu2EnvZero: flags.pu2EnvZero,
      pu2Duty: (reg[0x16] >> 6) & 3,
      pu2Env: reg[0x17],
      pu2Per: reg[0x18] | ((reg[0x19] & 7) << 8),
      wavTrig: flags.wavTrig,
      wavPitchChg: flags.wavPitchChg,
      wavMute: flags.wavMute,
      wavVol: reg[0x1c] & 0x60,
      wavPer: reg[0x1d] | ((reg[0x1e] & 7) << 8),
      noiTrig: flags.noiTrig,
      noiEnv: reg[0x21],
      noiPoly: reg[0x22],
    };
    commits.push(rec);
    if ((rec.pu1Trig && (rec.pu1Env & 0xf8)) || (rec.pu2Trig && (rec.pu2Env & 0xf8)) || (rec.wavTrig && rec.wavVol) || (rec.noiTrig && (rec.noiEnv & 0xf8))) {
      onsetTicks.push(tick);
    }
  };

  let curTick = -1;
  let flags = {
    pu1Trig: false, pu1PitchChg: false, pu1EnvZero: false,
    pu2Trig: false, pu2PitchChg: false, pu2EnvZero: false,
    wavTrig: false, wavPitchChg: false, wavMute: false,
    noiTrig: false,
  };
  const resetFlags = () => {
    flags.pu1Trig = false; flags.pu1PitchChg = false; flags.pu1EnvZero = false;
    flags.pu2Trig = false; flags.pu2PitchChg = false; flags.pu2EnvZero = false;
    flags.wavTrig = false; flags.wavPitchChg = false; flags.wavMute = false;
    flags.noiTrig = false;
  };

  let off = 20;
  for (let i = 0; i < nEvents && off + 8 <= bytes.length; i++, off += 8) {
    const tick = dv.getUint32(off, true);
    const r = bytes[off + 4];
    const v = bytes[off + 5];
    if (curTick !== -1 && tick !== curTick) {
      flushTick(curTick, flags);
      resetFlags();
    }
    curTick = tick;
    if (r >= 0x10 && r < 0x40) reg[r] = v;
    if (r >= 0x30 && r < 0x40) {
      waveRam[r - 0x30] = v;
      waveWritten = true;
    }
    if (r === 0x14 && (v & 0x80)) flags.pu1Trig = true;
    else if (r === 0x13 || r === 0x14) flags.pu1PitchChg = true;
    else if (r === 0x12 && (v & 0xf8) === 0) flags.pu1EnvZero = true;

    if (r === 0x19 && (v & 0x80)) flags.pu2Trig = true;
    else if (r === 0x18 || r === 0x19) flags.pu2PitchChg = true;
    else if (r === 0x17 && (v & 0xf8) === 0) flags.pu2EnvZero = true;

    if (r === 0x1e && (v & 0x80)) flags.wavTrig = true;
    else if (r === 0x1d || r === 0x1e) flags.wavPitchChg = true;
    else if (r === 0x1c && (v & 0x60) === 0) flags.wavMute = true;

    if (r === 0x23 && (v & 0x80)) flags.noiTrig = true;
  }
  if (curTick !== -1) flushTick(curTick, flags);

  const { bpm: safeBpm, ticksPerStep } = estimateStepTicks(onsetTicks, tickHz, bpm, trustBpm);
  const maxSteps = maxBars * 16;
  const estSteps = totalTicks > 0 ? Math.min(maxSteps, Math.max(64, Math.ceil(totalTicks / ticksPerStep))) : 256;

  const chanSteps = Array.from({ length: 4 }, () =>
    Array.from({ length: estSteps }, () => ({ midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false })),
  );

  // Pass 2: quantize committed ticks and measure real timbre features
  const lastMidi = [0, 0, 0, 0];
  const pu1DutyCounts = new Map();
  const pu1EnvCounts = new Map();
  const pu2DutyCounts = new Map();
  const pu2EnvCounts = new Map();
  const pu2StepPitches = Array.from({ length: estSteps }, () => new Set());
  const wavNoteSteps = [];
  let wavCurStart = -1;
  let noiCount = 0;
  let metalCount = 0;

  for (let i = 0; i < commits.length; i++) {
    const rec = commits[i];
    const step = Math.floor(rec.tick / ticksPerStep);
    if (step < 0 || step >= estSteps) continue;

    // PU1
    if (rec.pu1Trig || (rec.pu1PitchChg && lastMidi[0] > 0 && (rec.pu1Env & 0xf8))) {
      const m = rec.pu1Per < 2048 ? hzToMidi(131072 / (2048 - rec.pu1Per)) : 0;
      if (m > 0 && (rec.pu1Env & 0xf8)) {
        if (rec.pu1Trig || m !== lastMidi[0]) {
          if (chanSteps[0][step].midi === 0 || rec.pu1Trig) chanSteps[0][step].midi = m;
          lastMidi[0] = m;
          if (rec.pu1Trig) {
            pu1DutyCounts.set(rec.pu1Duty, (pu1DutyCounts.get(rec.pu1Duty) || 0) + 1);
            const es = classifyGbEnvDecay(rec.pu1Env);
            pu1EnvCounts.set(es, (pu1EnvCounts.get(es) || 0) + 1);
          }
        }
      }
    }
    if (rec.pu1EnvZero && lastMidi[0] > 0) {
      if (chanSteps[0][step].midi === 0) chanSteps[0][step].kill = true;
      lastMidi[0] = 0;
    }

    // PU2
    if (rec.pu2Trig || (rec.pu2PitchChg && lastMidi[1] > 0 && (rec.pu2Env & 0xf8))) {
      const m = rec.pu2Per < 2048 ? hzToMidi(131072 / (2048 - rec.pu2Per)) : 0;
      if (m > 0 && (rec.pu2Env & 0xf8)) {
        pu2StepPitches[step].add(m);
        if (rec.pu2Trig || (m !== lastMidi[1] && chanSteps[1][step].midi === 0)) {
          if (chanSteps[1][step].midi === 0 || rec.pu2Trig) chanSteps[1][step].midi = m;
          lastMidi[1] = m;
          if (rec.pu2Trig) {
            pu2DutyCounts.set(rec.pu2Duty, (pu2DutyCounts.get(rec.pu2Duty) || 0) + 1);
            const es = classifyGbEnvDecay(rec.pu2Env);
            pu2EnvCounts.set(es, (pu2EnvCounts.get(es) || 0) + 1);
          }
        }
      }
    }
    if (rec.pu2EnvZero && lastMidi[1] > 0) {
      if (chanSteps[1][step].midi === 0) chanSteps[1][step].kill = true;
      lastMidi[1] = 0;
    }

    // WAV (atomic NR33+NR34 committed)
    if ((rec.wavTrig || rec.wavPitchChg) && rec.wavVol) {
      const m = rec.wavPer < 2048 ? hzToMidi(65536 / (2048 - rec.wavPer)) : 0;
      if (m > 0 && (rec.wavTrig || m !== lastMidi[2])) {
        if (wavCurStart >= 0 && step > wavCurStart) wavNoteSteps.push(step - wavCurStart);
        wavCurStart = step;
        if (chanSteps[2][step].midi === 0 || rec.wavTrig) chanSteps[2][step].midi = m;
        lastMidi[2] = m;
      }
    }
    if (rec.wavMute && lastMidi[2] > 0) {
      if (wavCurStart >= 0) {
        wavNoteSteps.push(Math.max(1, step - wavCurStart));
        wavCurStart = -1;
      }
      if (chanSteps[2][step].midi === 0) chanSteps[2][step].kill = true;
      lastMidi[2] = 0;
    }

    // NOI (classify directly from NR43)
    if (rec.noiTrig && (rec.noiEnv & 0xf8)) {
      const cls = classifyGbNoiseByte(rec.noiPoly);
      chanSteps[3][step] = { midi: cls.midi, drumKind: cls.kind, ins: 3, fxCmd: "", fxVal: 0, kill: false };
      noiCount++;
      if (cls.kind === "metal") metalCount++;
    }
  }
  if (wavCurStart >= 0) wavNoteSteps.push(Math.max(1, estSteps - wavCurStart));

  let pu2ActiveSteps = 0;
  let pu2ArpSteps = 0;
  for (let s = 0; s < estSteps; s++) {
    if (pu2StepPitches[s].size > 0) {
      pu2ActiveSteps++;
      if (pu2StepPitches[s].size >= 3) pu2ArpSteps++;
    }
  }
  const avgWavSpan = wavNoteSteps.length ? wavNoteSteps.reduce((a, b) => a + b, 0) / wavNoteSteps.length : 2;
  const timbreProfile = {
    lead: {
      duty: modeOfCounts(pu1DutyCounts, 2),
      envStyle: modeOfCounts(pu1EnvCounts, "medium"),
      waveStyle: "pulse",
    },
    harmony: {
      duty: modeOfCounts(pu2DutyCounts, 1),
      envStyle: modeOfCounts(pu2EnvCounts, "medium"),
      waveStyle: "pulse",
      isArp: pu2ActiveSteps > 0 && pu2ArpSteps / pu2ActiveSteps > 0.2,
    },
    bass: {
      waveStyle: waveWritten ? classifyWaveRoughness(waveRam) : "sub",
      envStyle: avgWavSpan >= 2 ? "sustain" : "pluck",
    },
    drums: {
      metallic: noiCount > 0 && metalCount > noiCount * 0.35,
    },
  };

  const framesPerStep = Math.max(4, Math.round((60 * 60) / (safeBpm * 4)));
  const bars = Math.ceil(estSteps / 16);
  return {
    title,
    bpm: safeBpm,
    bars,
    totalSteps: estSteps,
    framesPerStep,
    durationSec: Math.round((estSteps * framesPerStep) / 60),
    chanSteps,
    timbreProfile,
  };
}

export function midiToName(midi) {
  if (!midi || midi <= 0) return "---";
  const m = clamp(midi | 0, 12, 108);
  return `${NOTE_NAMES[m % 12]}${Math.floor(m / 12) - 1}`;
}

export function clamp(v, lo, hi) {
  return Math.max(lo, Math.min(hi, v));
}

export function makeEmptyPhrase(id) {
  return {
    id,
    steps: Array.from({ length: 16 }, () => ({ note: 0, ins: 0, fxCmd: "", fxVal: 0 })),
  };
}

export function makeEmptyChain(id) {
  return {
    id,
    entries: Array.from({ length: 16 }, () => ({ phrase: -1, transpose: 0 })),
  };
}

export function makeEmptyTable(id) {
  return {
    id,
    rows: Array.from({ length: 16 }, () => ({ vol: 0, tsp: 0, cmd1: "", val1: 0, cmd2: "", val2: 0 })),
  };
}

export const DEFAULT_GROOVES = [
  [6, 6], // 00: Straight
  [7, 5], // 01: Light Swing
  [8, 4], // 02: Shuffle
  [5, 7], // 03: Reverse Swing
  [4, 4], // 04: Fast Double
  [9, 3], // 05: Heavy Triplet
  [6, 6, 7, 5], // 06: Humanize
  [8, 6, 5, 5], // 07: Funk Bounce
];

export function ensureTablesAndGrooves(song) {
  song.tables = Array.isArray(song.tables) ? song.tables : [];
  while (song.tables.length < 16) song.tables.push(makeEmptyTable(song.tables.length));
  song.grooves = Array.isArray(song.grooves) ? song.grooves : [];
  for (let i = song.grooves.length; i < 8; i++) {
    song.grooves.push(DEFAULT_GROOVES[i % DEFAULT_GROOVES.length].slice());
  }
  return song;
}

export const OPLL_PATCH_NAMES = [
  "User Patch",
  "Violin",
  "Guitar",
  "Piano",
  "Flute",
  "Clarinet",
  "Oboe",
  "Trumpet",
  "Organ",
  "Horn",
  "Synth",
  "Harpsichord",
  "Vibraphone",
  "Synth Bass",
  "Acoustic Bass",
  "Elec Guitar",
];

/**
 * Console specifications: native channel topologies, screens, and FX vocabulary.
 */
export const CONSOLE_TRACKER_SPECS = {
  nes: {
    id: "nes",
    name: "LSDj-NES",
    chip: "Ricoh 2A03 (5-Ch + DMC)",
    accent: "#ef6351",
    hwScreenName: "DMC Kit",
    hwScreenKey: "D",
    channels: [
      { id: "PU1", role: "lead", label: "PU1" },
      { id: "PU2", role: "harmony", label: "PU2" },
      { id: "TRI", role: "bass", label: "TRI" },
      { id: "NOI", role: "drums", label: "NOI" },
      { id: "DMC", role: "dpcm", label: "DMC" },
    ],
    fxHelp: "A:Table C:Chord D:Delay E:Env F:Fine G:Groove H:Hop K:Kill L:Linear P:Pitch R:Retrig S:Sweep V:Vib W:Duty",
  },
  gen: {
    id: "gen",
    name: "LSDj-MD",
    chip: "YM2612 6-FM/DAC + SN76489 4-PSG (10-Ch)",
    accent: "#38bdf8",
    hwScreenName: "FM Ops",
    hwScreenKey: "F",
    channels: [
      { id: "FM1", role: "lead", label: "FM1" },
      { id: "FM2", role: "harmony", label: "FM2" },
      { id: "FM3", role: "bass", label: "FM3" },
      { id: "FM4", role: "pad", label: "FM4" },
      { id: "FM5", role: "accent", label: "FM5" },
      { id: "FM6", role: "dac", label: "DAC" },
      { id: "PSG1", role: "arp1", label: "PS1" },
      { id: "PSG2", role: "arp2", label: "PS2" },
      { id: "PSG3", role: "arp3", label: "PS3" },
      { id: "PSGN", role: "hats", label: "PSN" },
    ],
    fxHelp: "A:Table C:Chord D:Delay E:TL-Mod F:Detune G:Groove H:Hop K:KeyOff L:LFO O:Pan P:Pitch R:Retrig V:Vib",
  },
  sid: {
    id: "sid",
    name: "LSDj-SID",
    chip: "MOS 6581 / 8580 (3-Ch + Analog Filter)",
    accent: "#f59e0b",
    hwScreenName: "Filter/Wave",
    hwScreenKey: "F",
    channels: [
      { id: "V1", role: "lead", label: "V1" },
      { id: "V2", role: "harmony", label: "V2" },
      { id: "V3", role: "bass", label: "V3" },
    ],
    fxHelp: "A:Table C:Arp D:Delay E:Cutoff F:Res G:Groove H:Hop K:GateOff P:Pitch R:Ring S:Sync V:Vib W:PW",
  },
  sms: {
    id: "sms",
    name: "LSDj-SMS",
    chip: "SN76489 PSG + CH3-Link + YM2413 FM",
    accent: "#c084fc",
    hwScreenName: "CH3/OPLL",
    hwScreenKey: "F",
    channels: [
      { id: "SQ1", role: "lead", label: "SQ1" },
      { id: "SQ2", role: "harmony", label: "SQ2" },
      { id: "SQ3", role: "bass", label: "SQ3" },
      { id: "NOI", role: "drums", label: "NOI" },
    ],
    fxHelp: "A:Table C:Arp D:Delay E:Attn G:Groove H:Hop K:Kill L:CH3-Link M:FM-Patch P:Pitch R:Retrig V:Vib",
  },
  gb: {
    id: "gb",
    name: "LSDj-GB",
    chip: "DMG-01 APU (4-Ch)",
    accent: "#b8ec3c",
    hwScreenName: "Wave Synth",
    hwScreenKey: "W",
    channels: [
      { id: "PU1", role: "lead", label: "PU1" },
      { id: "PU2", role: "harmony", label: "PU2" },
      { id: "WAV", role: "bass", label: "WAV" },
      { id: "NOI", role: "drums", label: "NOI" },
    ],
    fxHelp: "A:Table C:Chord D:Delay E:Env G:Groove H:Hop K:Kill L:Slide O:Pan P:Pitch R:Retrig S:Sweep V:Vib W:Duty",
  },
};

/**
 * Create a standardized ChipSong container for any target console.
 * Supports both flat `channels[].steps` (legacy/adapter) AND full hierarchical
 * `songRows -> chains -> phrases -> tables -> grooves -> instruments`.
 */
export function createChipSong({
  sys,
  title = "UNTITLED",
  bpm = 128,
  channels = [],
  grooves = [[6, 6], [7, 5]],
  instruments = [],
  tables = [],
  songRows = null,
  chains = null,
  phrases = null,
  hwConfig = {},
}) {
  const tablesOut = tables.slice();
  while (tablesOut.length < 16) tablesOut.push(makeEmptyTable(tablesOut.length));
  const groovesOut = grooves.slice();
  for (let i = groovesOut.length; i < 8; i++) {
    groovesOut.push(DEFAULT_GROOVES[i % DEFAULT_GROOVES.length].slice());
  }
  return {
    version: 2,
    sys,
    title: String(title || "UNTITLED").slice(0, 28),
    bpm: clamp(Math.round(bpm || 128), 70, 210),
    channels,
    grooves: groovesOut,
    instruments,
    tables: tablesOut,
    songRows,
    chains,
    phrases,
    hwConfig,
  };
}

/**
 * Flatten a hierarchical ChipSong (songRows -> chains -> phrases) into per-channel
 * step arrays so any chip compiler can render it directly.
 */
export function flattenChipSong(chipSong, { maxBars = 48 } = {}) {
  if (!chipSong.songRows || !chipSong.chains || !chipSong.phrases) {
    return chipSong.channels;
  }
  const spec = CONSOLE_TRACKER_SPECS[chipSong.sys] || CONSOLE_TRACKER_SPECS.nes;
  const numCh = spec.channels.length;
  const outSteps = Array.from({ length: numCh }, () => []);

  // Compute max bar span per song row so empty chain slots emit matching silence and never shift later rows out of sync.
  const rowBars = chipSong.songRows.map((row) => {
    let maxB = 0;
    for (let ch = 0; ch < numCh; ch++) {
      const chainId = row?.[ch];
      if (chainId === undefined || chainId === -1 || chainId < 0) continue;
      if (chainId === 0xff && !chipSong.chains[0xff]) continue;
      const chain = chipSong.chains[chainId];
      if (!chain) continue;
      let count = 0;
      for (const entry of chain.entries) {
        if (entry.phrase < 0 || (entry.phrase === 0xff && !chipSong.phrases[0xff])) break;
        count++;
      }
      if (count > maxB) maxB = count;
    }
    return maxB;
  });

  for (let ch = 0; ch < numCh; ch++) {
    const dst = outSteps[ch];
    const isDrum = ["drums", "dpcm", "dac", "hats"].includes(spec.channels[ch].role);
    for (let r = 0; r < chipSong.songRows.length && dst.length < maxBars * 16; r++) {
      const chainId = chipSong.songRows[r]?.[ch];
      const chain =
        chainId !== undefined && chainId >= 0 && !(chainId === 0xff && !chipSong.chains[0xff])
          ? chipSong.chains[chainId]
          : null;
      if (!chain) {
        const padSteps = Math.min(maxBars * 16 - dst.length, (rowBars[r] || 0) * 16);
        for (let k = 0; k < padSteps; k++) dst.push({ midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false });
        continue;
      }
      let emittedBars = 0;
      for (const entry of chain.entries) {
        if (dst.length >= maxBars * 16) break;
        if (entry.phrase < 0 || (entry.phrase === 0xff && !chipSong.phrases[0xff])) break;
        const phr = chipSong.phrases[entry.phrase];
        if (!phr) continue;
        emittedBars++;
        const tsp = entry.transpose || 0;
        for (let s = 0; s < 16; s++) {
          const st = phr.steps[s] || { note: 0, ins: 0, fxCmd: "", fxVal: 0 };
          const midi = st.note > 0 ? (isDrum ? st.note : clamp(st.note + tsp, 24, 96)) : 0;
          dst.push({
            midi,
            ins: st.ins || 0,
            fxCmd: st.fxCmd || "",
            fxVal: st.fxVal || 0,
            kill: st.fxCmd === "K",
          });
        }
      }
      const remBars = Math.max(0, (rowBars[r] || 0) - emittedBars);
      const padSteps = Math.min(maxBars * 16 - dst.length, remBars * 16);
      for (let k = 0; k < padSteps; k++) dst.push({ midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false });
    }
  }

  const totalSteps = Math.max(64, Math.min(maxBars * 16, Math.max(...outSteps.map((a) => a.length))));
  return spec.channels.map((meta, ch) => {
    const arr = outSteps[ch];
    if (arr.length === 0) {
      return {
        ...meta,
        steps: Array.from({ length: totalSteps }, () => ({ midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false })),
      };
    }
    const orig = arr.length;
    while (arr.length < totalSteps) arr.push(arr[arr.length % orig]);
    return { ...meta, steps: arr.slice(0, totalSteps) };
  });
}

/**
 * Pack flat per-channel step arrays into a real hierarchical LSDj Song -> Chains -> Phrases
 * structure so any adapted or imported song can be edited natively in the LSDj UI!
 */
export function packFlatStepsToHierarchy(chipSong) {
  const channels = chipSong.channels || [];
  const numCh = channels.length;
  const totalSteps = Math.max(64, channels[0]?.steps?.length || 64);
  const totalBars = Math.ceil(totalSteps / 16);
  const chainsPerCh = Math.ceil(totalBars / 4);

  const phrases = [];
  const chains = [];
  const songRows = Array.from({ length: chainsPerCh }, () => new Array(numCh).fill(-1));

  for (let ch = 0; ch < numCh; ch++) {
    const steps = channels[ch].steps || [];
    for (let c = 0; c < chainsPerCh; c++) {
      const chain = makeEmptyChain(chains.length);
      for (let b = 0; b < 4; b++) {
        const barIdx = c * 4 + b;
        if (barIdx >= totalBars) break;
        const phr = makeEmptyPhrase(phrases.length);
        for (let s = 0; s < 16; s++) {
          const ev = steps[barIdx * 16 + s];
          if (ev) {
            phr.steps[s] = {
              note: ev.midi || 0,
              ins: ev.ins || 0,
              fxCmd: ev.kill ? "K" : (typeof ev.fxCmd === "string" ? ev.fxCmd : ""),
              fxVal: ev.fxVal || 0,
            };
          }
        }
        phrases.push(phr);
        chain.entries[b] = { phrase: phr.id, transpose: 0 };
      }
      chains.push(chain);
      songRows[c][ch] = chain.id;
    }
  }

  chipSong.songRows = songRows;
  chipSong.chains = chains;
  chipSong.phrases = phrases;
  return chipSong;
}

/**
 * Extract musical roles (lead, harmony, bass, drums, barChords) from ANY decoded LSDj song
 * OR any existing ChipSong (enabling full bidirectional adaptation between all 5 consoles!).
 */
function inferTimbreFromChipSong(source) {
  const tp = defaultTimbreProfile();
  const ins = Array.isArray(source.instruments) ? source.instruments : [];
  const hw = source.hwConfig || {};
  const i0 = ins[0] || {};
  const i1 = ins[1] || {};
  const i2 = ins[2] || {};
  const i3 = ins[3] || {};

  if (source.sys === "gen") {
    tp.lead.waveStyle = "fm";
    tp.harmony.waveStyle = "fm";
    tp.lead.envStyle = (i0.dr?.[3] ?? 8) >= 12 ? "pluck" : (i0.dr?.[3] ?? 8) <= 4 ? "sustain" : "medium";
    tp.harmony.envStyle = (i1.dr?.[3] ?? 8) >= 12 ? "pluck" : (i1.dr?.[3] ?? 8) <= 4 ? "sustain" : "medium";
    tp.bass.waveStyle = (i2.algo ?? 0) <= 1 && (i2.fb ?? 0) >= 5 ? "acid" : "sub";
    tp.bass.envStyle = (i2.dr?.[3] ?? 6) >= 12 ? "pluck" : "sustain";
    return tp;
  }
  if (source.sys === "sid") {
    const w0 = i0.wave ?? 0x41;
    tp.lead.waveStyle = w0 === 0x21 ? "saw" : "pulse";
    const pw0 = i0.pwTable?.[0] ?? i0.pw ?? 0x0500;
    tp.lead.duty = pw0 <= 0x02a0 ? 0 : pw0 <= 0x0550 ? 1 : 2;
    const dec0 = (i0.adsr?.[0] ?? 0x09) & 0x0f;
    tp.lead.envStyle = dec0 <= 5 ? "pluck" : ((i0.adsr?.[1] ?? 0x95) >> 4) >= 11 ? "sustain" : "medium";
    tp.harmony.waveStyle = (i1.wave ?? 0x61) === 0x21 ? "saw" : "pulse";
    tp.harmony.isArp = Boolean(i1.arpEnable);
    tp.bass.waveStyle = (i2.wave ?? 0x21) === 0x11 ? "sub" : "saw";
    return tp;
  }

  // GB / NES / SMS
  if (Number.isFinite(i0.duty)) tp.lead.duty = clamp(i0.duty | 0, 0, 3);
  else if (Array.isArray(i0.dutyTable) && i0.dutyTable.length) tp.lead.duty = clamp(i0.dutyTable[0] | 0, 0, 3);
  if (Number.isFinite(i0.env)) tp.lead.envStyle = classifyGbEnvDecay(i0.env);
  else if (Array.isArray(i0.volTable) && i0.volTable.length) {
    const last = i0.volTable[i0.volTable.length - 1];
    tp.lead.envStyle = last <= 2 && i0.volTable.length <= 5 ? "pluck" : last >= 8 ? "sustain" : "medium";
  }

  if (Number.isFinite(i1.duty)) tp.harmony.duty = clamp(i1.duty | 0, 0, 3);
  else if (Array.isArray(i1.dutyTable) && i1.dutyTable.length) tp.harmony.duty = clamp(i1.dutyTable[0] | 0, 0, 3);
  if (Number.isFinite(i1.env)) tp.harmony.envStyle = classifyGbEnvDecay(i1.env);
  else if (Array.isArray(i1.volTable) && i1.volTable.length) {
    const last = i1.volTable[i1.volTable.length - 1];
    tp.harmony.envStyle = last <= 2 && i1.volTable.length <= 5 ? "pluck" : last >= 8 ? "sustain" : "medium";
  }
  tp.harmony.isArp = Boolean(i1.arpEnable);

  if (hw.wavePreset === "sub" || hw.wavePreset === "saw" || hw.wavePreset === "acid") tp.bass.waveStyle = hw.wavePreset;
  else if (i2.wavePreset === "sub" || i2.wavePreset === "saw" || i2.wavePreset === "acid") tp.bass.waveStyle = i2.wavePreset;
  tp.bass.envStyle = i2.gateLastFrame === true ? "pluck" : "sustain";
  tp.drums.metallic = Boolean(hw.metallicNoise || hw.metallicToms || i3.metallic);
  return tp;
}

export function extractMusicalRoles(source) {
  // Case A: decoded raw LSDj (.lsdsng) or GBST/EMU timeline
  if (source.chanSteps) {
    const totalSteps = source.totalSteps;
    return buildRolesObject({
      title: source.title,
      bpm: source.bpm,
      totalSteps,
      framesPerStep: source.framesPerStep,
      lead: source.chanSteps[0],
      harmony: source.chanSteps[1],
      bass: source.chanSteps[2],
      drums: source.chanSteps[3],
      timbreProfile: source.timbreProfile ? normalizeTimbreProfile(source.timbreProfile) : defaultTimbreProfile(),
    });
  }

  // Case B: existing ChipSong (NES / Genesis / SID / SMS / GB)
  const flat = flattenChipSong(source);
  const totalSteps = Math.max(64, flat[0]?.steps?.length || 64);
  const empty = () => Array.from({ length: totalSteps }, () => ({ midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false }));
  const findRole = (...names) => flat.find((c) => names.includes(c.role))?.steps || null;

  const lead = findRole("lead", "lead+filter") || flat[0]?.steps || empty();
  const harmony = findRole("harmony", "arp", "arp1", "arp+snare", "pad") || flat[1]?.steps || empty();
  const bass = findRole("bass", "ch3-bass", "bass+kick") || flat[2]?.steps || empty();

  // Merge drum roles (drums + dpcm + dac + hats) into one unified drum track
  const drumSources = flat.filter((c) => ["drums", "dpcm", "dac", "hats", "drums+link"].includes(c.role));
  const drums = empty();
  for (let s = 0; s < totalSteps; s++) {
    for (const ds of drumSources) {
      if (ds.steps[s]?.midi > 0) {
        drums[s] = { ...ds.steps[s] };
        break;
      }
    }
  }

  const timbreProfile = source.timbreProfile
    ? normalizeTimbreProfile(source.timbreProfile)
    : inferTimbreFromChipSong(source);

  const framesPerStep = Math.max(4, Math.round((60 * 60) / ((source.bpm || 128) * 4)));
  return buildRolesObject({
    title: source.title,
    bpm: source.bpm || 128,
    totalSteps,
    framesPerStep,
    lead,
    harmony,
    bass,
    drums,
    timbreProfile,
  });
}

function buildRolesObject({ title, bpm, totalSteps, framesPerStep, lead, harmony, bass, drums, timbreProfile }) {
  const bars = Math.ceil(totalSteps / 16);
  const barChords = [];
  for (let b = 0; b < bars; b++) {
    const start = b * 16;
    let root = 0;
    const pcs = new Set();
    for (let s = start; s < Math.min(totalSteps, start + 16); s++) {
      if (bass[s]?.midi > 0 && !root) root = bass[s].midi;
      if (bass[s]?.midi > 0) pcs.add(bass[s].midi % 12);
      if (harmony[s]?.midi > 0) pcs.add(harmony[s].midi % 12);
      if (lead[s]?.midi > 0) pcs.add(lead[s].midi % 12);
    }
    if (!root) root = 48;
    const rootPc = root % 12;
    const isMinor = pcs.has((rootPc + 3) % 12) && !pcs.has((rootPc + 4) % 12);
    const third = isMinor ? 3 : 4;
    barChords.push({ root, isMinor, intervals: [0, third, 7, isMinor ? 10 : 12] });
  }

  const drumHits = drums.map((ev) => {
    if (!ev || ev.kill || ev.midi <= 0) return null;
    if (ev.drumKind === "kick" || ev.drumKind === "snare" || ev.drumKind === "metal" || ev.drumKind === "hat") {
      return { kind: ev.drumKind, pitch: ev.midi };
    }
    if (ev.midi <= 38) return { kind: "kick", pitch: ev.midi };
    if (ev.midi <= 50) return { kind: "snare", pitch: ev.midi };
    if (ev.midi <= 55) return { kind: "metal", pitch: ev.midi };
    return { kind: "hat", pitch: ev.midi };
  });

  const hasExplicitDrums = drumHits.some(Boolean);
  return {
    title: title || "UNTITLED",
    bpm,
    bars,
    totalSteps,
    framesPerStep,
    durationSec: Math.round((totalSteps * framesPerStep) / 60),
    lead,
    harmony,
    bass,
    drums,
    drumHits,
    hasExplicitDrums,
    barChords,
    timbreProfile: normalizeTimbreProfile(timbreProfile),
  };
}

/**
 * Convert 60 Hz per-channel WASM emulator telemetry frames (NES, Genesis, C64 SID, SMS, 486 Tracker)
 * into a 4-role musical timeline ({ title, bpm, totalSteps, framesPerStep, chanSteps[0..3], timbreProfile })
 * preserving the real melody, harmony, bassline, percussion, and timbre character for Switch Machine.
 */
export function decodeEmuFramesToTimeline({
  sys = "nes",
  frames = 0,
  nCh = 4,
  bpm = 128,
  notes,
  levels,
  title = "ADAPTED",
}) {
  const totalFrames = Math.max(0, frames | 0);
  const chCount = Math.max(1, Math.min(8, nCh | 0));
  const rawBpm = Number(bpm) || 0;
  const trustBpm = rawBpm >= 72 && rawBpm <= 200 && Math.round(rawBpm) !== 128;

  if (!notes || !levels || totalFrames === 0) {
    const safeBpm = clamp(Math.round(rawBpm || 128), 72, 200);
    const framesPerStep = Math.max(4, Math.round((60 * 60) / (safeBpm * 4)));
    const totalSteps = 64;
    const chanSteps = Array.from({ length: 4 }, () =>
      Array.from({ length: totalSteps }, () => ({ midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false })),
    );
    return { title, bpm: safeBpm, totalSteps, framesPerStep, chanSteps, timbreProfile: defaultTimbreProfile() };
  }

  // Detect note-onset frames across active channels for tempo estimation when bpm is default/unset
  const onsetFrames = [];
  for (let c = 0; c < chCount; c++) {
    let prevLv = 0;
    let prevNt = 0;
    for (let f = 0; f < totalFrames; f++) {
      const idx = f * 8 + c;
      const lv = levels[idx] || 0;
      const nt = notes[idx] || 0;
      if (lv > 18 && ((nt >= 24 && nt !== prevNt) || lv > prevLv + 36)) onsetFrames.push(f);
      prevLv = lv;
      prevNt = nt;
    }
  }
  const { bpm: safeBpm } = estimateStepTicks(onsetFrames, 60, rawBpm || 128, trustBpm);
  const framesPerStep = Math.max(4, Math.round((60 * 60) / (safeBpm * 4)));
  const rawSteps = Math.max(64, Math.min(256, Math.ceil(totalFrames / framesPerStep)));
  const totalSteps = Math.max(64, Math.ceil(rawSteps / 16) * 16);
  const chanSteps = Array.from({ length: 4 }, () =>
    Array.from({ length: totalSteps }, () => ({ midi: 0, ins: 0, fxCmd: "", fxVal: 0, kill: false })),
  );

  // Analyze each hardware channel's note count, median MIDI pitch, and active run length
  const chStats = [];
  for (let c = 0; c < chCount; c++) {
    const pitches = [];
    let peakSum = 0;
    let activeFrames = 0;
    let runs = 0;
    let inRun = false;
    for (let f = 0; f < totalFrames; f++) {
      const idx = f * 8 + c;
      const lv = levels[idx] || 0;
      const nt = notes[idx] || 0;
      if (lv > 12) {
        if (!inRun) { runs++; inRun = true; }
        activeFrames++;
        peakSum += lv;
        if (nt >= 24 && nt <= 108) pitches.push(nt);
      } else {
        inRun = false;
      }
    }
    pitches.sort((a, b) => a - b);
    const median = pitches.length ? pitches[pitches.length >> 1] : 0;
    const avgRunFrames = runs > 0 ? activeFrames / runs : 12;
    chStats.push({ c, median, pitchedCount: pitches.length, activeFrames, avgLv: activeFrames ? peakSum / activeFrames : 0, avgRunFrames });
  }

  let leadCh = 0;
  let harmCh = 1;
  let bassCh = 2;
  let drumChs = [3];

  if (sys === "nes") {
    const s0 = chStats[0];
    const s1 = chStats[1];
    if (s0 && s1 && s0.pitchedCount > 4 && s1.pitchedCount > 4) {
      const score0 = s0.pitchedCount * 0.5 + s0.median;
      const score1 = s1.pitchedCount * 0.5 + s1.median;
      leadCh = score1 > score0 ? 1 : 0;
      harmCh = leadCh === 0 ? 1 : 0;
    } else {
      leadCh = 0;
      harmCh = 1;
    }
    bassCh = 2;
    drumChs = chCount >= 5 ? [3, 4] : [3];
  } else if (sys === "sid") {
    const tonal = chStats.slice(0, Math.min(3, chCount)).filter((s) => s.pitchedCount > 4).sort((a, b) => b.median - a.median);
    leadCh = tonal[0]?.c ?? 0;
    harmCh = tonal[1]?.c ?? (leadCh === 0 ? 1 : 0);
    bassCh = tonal[2]?.c ?? 2;
    drumChs = chStats.slice(0, Math.min(3, chCount)).filter((s) => s.pitchedCount <= 4 && s.activeFrames > 6).map((s) => s.c);
    if (!drumChs.length) drumChs = [];
  } else if (sys === "sms") {
    const tonal = chStats.slice(0, Math.min(3, chCount)).filter((s) => s.pitchedCount > 4).sort((a, b) => b.median - a.median);
    leadCh = tonal[0]?.c ?? 0;
    harmCh = tonal[1]?.c ?? 1;
    bassCh = tonal[2]?.c ?? 2;
    drumChs = [3];
  } else {
    const drumSet = new Set(sys === "gen" ? [5, 7] : []);
    const tonal = chStats
      .filter((s) => !drumSet.has(s.c) && s.pitchedCount > 6)
      .sort((a, b) => b.median - a.median);
    if (tonal.length >= 3) {
      leadCh = tonal[0].c;
      harmCh = tonal[1].c;
      bassCh = tonal[tonal.length - 1].c;
    } else if (tonal.length === 2) {
      leadCh = tonal[0].c;
      harmCh = tonal[0].c;
      bassCh = tonal[1].c;
    } else if (tonal.length === 1) {
      leadCh = tonal[0].c;
      harmCh = tonal[0].c;
      bassCh = tonal[0].c;
    }
    drumChs = sys === "gen"
      ? [5, 7].filter((c) => c < chCount)
      : chStats.filter((s) => s.pitchedCount <= 6 && s.activeFrames > 8).map((s) => s.c);
  }

  let harmActiveSteps = 0;
  let harmArpSteps = 0;
  const mapRole = (dstCh, srcCh, clampLo, clampHi) => {
    let prevMidi = 0;
    let prevLv = 0;
    for (let s = 0; s < totalSteps; s++) {
      const f0 = s * framesPerStep;
      if (f0 >= totalFrames) break;
      const f1 = Math.min(totalFrames, f0 + framesPerStep);
      let bestMidi = 0;
      let maxLv = 0;
      const stepPitches = dstCh === 1 ? new Set() : null;
      const startLv = levels[f0 * 8 + srcCh] || 0;
      for (let f = f0; f < f1; f++) {
        const idx = f * 8 + srcCh;
        const lv = levels[idx] || 0;
        const nt = notes[idx] || 0;
        if (lv > maxLv) maxLv = lv;
        if (lv > 12 && nt >= 24 && nt <= 108) {
          if (!bestMidi) bestMidi = nt;
          if (stepPitches) stepPitches.add(nt);
        }
      }
      if (stepPitches && stepPitches.size > 0) {
        harmActiveSteps++;
        if (stepPitches.size >= 3) harmArpSteps++;
      }
      if (bestMidi > 0 && maxLv > 14) {
        const clampedMidi = clamp(bestMidi, clampLo, clampHi);
        const reattack = clampedMidi !== prevMidi || (startLv > prevLv + 28 && maxLv > 36);
        if (reattack) {
          chanSteps[dstCh][s] = { midi: clampedMidi, ins: dstCh, fxCmd: "", fxVal: 0, kill: false };
          prevMidi = clampedMidi;
        }
      } else if (prevMidi > 0 && maxLv <= 10) {
        chanSteps[dstCh][s] = { midi: 0, ins: 0, fxCmd: "K", fxVal: 0, kill: true };
        prevMidi = 0;
      }
      prevLv = maxLv;
    }
  };

  mapRole(0, leadCh, 48, 96);
  if (harmCh !== leadCh) mapRole(1, harmCh, 42, 88);
  if (bassCh !== leadCh) mapRole(2, bassCh, 28, 64);

  // Classify percussive hits from channel role + duration/level instead of modulo beat position
  let prevDrumLv = 0;
  for (let s = 0; s < totalSteps; s++) {
    const f0 = s * framesPerStep;
    if (f0 >= totalFrames) break;
    const f1 = Math.min(totalFrames, f0 + framesPerStep);
    let peak = 0;
    let peakCh = -1;
    let activeCount = 0;
    for (let f = f0; f < f1; f++) {
      let frameLv = 0;
      for (const dc of drumChs) {
        const lv = levels[f * 8 + dc] || 0;
        if (lv > frameLv) frameLv = lv;
        if (lv > peak) { peak = lv; peakCh = dc; }
      }
      if (frameLv > 20) activeCount++;
    }
    if (peak > 24 && peak > prevDrumLv + 12) {
      let kind = "hat";
      let hitPitch = 60;
      if (peakCh === 4 || peakCh === 5) {
        if (peak >= 80 || activeCount >= Math.max(2, framesPerStep >> 1)) {
          kind = "kick";
          hitPitch = 36;
        } else {
          kind = "snare";
          hitPitch = 48;
        }
      } else if (activeCount >= Math.max(3, Math.floor(framesPerStep * 0.55))) {
        kind = "snare";
        hitPitch = 48;
      }
      chanSteps[3][s] = { midi: hitPitch, drumKind: kind, ins: 3, fxCmd: "", fxVal: 0, kill: false };
    }
    prevDrumLv = peak;
  }

  const envFromRun = (r) => (r <= 7 ? "pluck" : r >= 18 ? "sustain" : "medium");
  const familyWave = sys === "gen" ? "fm" : sys === "sid" ? "saw" : "pulse";
  const timbreProfile = {
    lead: {
      duty: 2,
      envStyle: envFromRun(chStats[leadCh]?.avgRunFrames ?? 12),
      waveStyle: familyWave,
    },
    harmony: {
      duty: 1,
      envStyle: envFromRun(chStats[harmCh]?.avgRunFrames ?? 12),
      waveStyle: familyWave,
      isArp: harmActiveSteps > 0 && harmArpSteps / harmActiveSteps > 0.2,
    },
    bass: {
      waveStyle: sys === "gen" ? "acid" : sys === "sid" ? "saw" : "sub",
      envStyle: (chStats[bassCh]?.avgRunFrames ?? 12) <= 7 ? "pluck" : "sustain",
    },
    drums: {
      metallic: false,
    },
  };

  return { title, bpm: safeBpm, totalSteps, framesPerStep, chanSteps, timbreProfile };
}

/**
 * Compile extracted musical roles directly into a bit-exact 1989 Game Boy DMG-01
 * hardware APU register stream (`GBST`), enabling 100% client-side Switch Machine -> GB
 * for any NES, Genesis, C64 SID, SMS, or 486 Tracker track.
 */
export function compileRolesToGbst(roles) {
  const tickHz = 59.7275;
  const totalSteps = Math.max(64, roles.totalSteps || 64);
  const framesPerStep = Math.max(4, roles.framesPerStep || Math.round((60 * 60) / ((roles.bpm || 128) * 4)));
  const totalTicks = totalSteps * framesPerStep;
  const tp = normalizeTimbreProfile(roles.timbreProfile);
  const events = [];
  const wr = (tick, reg, val) => events.push([tick, reg & 0xff, val & 0xff]);

  // Power on DMG APU, full stereo mix, load wave matching source bass character into $FF30-$FF3F
  wr(0, 0x26, 0x80);
  wr(0, 0x24, 0x77);
  wr(0, 0x25, 0xff);
  wr(0, 0x1a, 0x00);
  const WAVES = {
    sub: [0x8a, 0xcd, 0xef, 0xff, 0xff, 0xed, 0xcb, 0xa8, 0x64, 0x32, 0x10, 0x00, 0x01, 0x23, 0x46, 0x78],
    saw: [0x00, 0x11, 0x22, 0x34, 0x45, 0x66, 0x78, 0x89, 0xaa, 0xbc, 0xcd, 0xde, 0xef, 0xfe, 0xb7, 0x31],
    acid: [0xff, 0xec, 0x96, 0x31, 0x02, 0x6b, 0xfe, 0xa5, 0x10, 0x03, 0x8d, 0xfc, 0x73, 0x10, 0x25, 0x9d],
  };
  const chosenWave = WAVES[tp.bass.waveStyle] || WAVES.sub;
  for (let i = 0; i < 16; i++) wr(0, 0x30 + i, chosenWave[i]);
  wr(0, 0x1a, 0x80);
  wr(0, 0x1c, 0x20); // WAV 100% output

  const leadEnv = tp.lead.envStyle === "pluck" ? 0xd2 : tp.lead.envStyle === "sustain" ? 0xc6 : 0xd3;
  const harmEnv = tp.harmony.envStyle === "pluck" ? 0xa2 : tp.harmony.envStyle === "sustain" ? 0x96 : 0xa3;
  const leadDuty = (tp.lead.duty & 3) << 6;
  const harmDuty = (tp.harmony.duty & 3) << 6;
  const puFreq = (midi) => clamp(Math.round(2048 - 131072 / midiToHz(midi)), 0, 2046);
  const wavFreq = (midi) => clamp(Math.round(2048 - 65536 / midiToHz(midi)), 0, 2046);

  for (let s = 0; s < totalSteps; s++) {
    const tk = s * framesPerStep;

    // CH1: Lead
    const ev0 = roles.lead?.[s];
    if (ev0?.kill) {
      wr(tk, 0x12, 0x00);
    } else if (ev0 && ev0.midi > 0) {
      const f = puFreq(clamp(ev0.midi, 45, 96));
      wr(tk, 0x10, 0x00);
      wr(tk, 0x11, leadDuty);
      wr(tk, 0x12, leadEnv);
      wr(tk, 0x13, f & 0xff);
      wr(tk, 0x14, 0x80 | ((f >> 8) & 0x07));
    }

    // CH2: Harmony
    const ev1 = roles.harmony?.[s];
    if (ev1?.kill) {
      wr(tk, 0x17, 0x00);
    } else if (ev1 && ev1.midi > 0) {
      const f = puFreq(clamp(ev1.midi, 40, 90));
      wr(tk, 0x16, harmDuty);
      wr(tk, 0x17, harmEnv);
      wr(tk, 0x18, f & 0xff);
      wr(tk, 0x19, 0x80 | ((f >> 8) & 0x07));
    }

    // CH3: Bass
    const ev2 = roles.bass?.[s];
    if (ev2?.kill) {
      wr(tk, 0x1c, 0x00);
    } else if (ev2 && ev2.midi > 0) {
      const f = wavFreq(clamp(ev2.midi, 28, 64));
      wr(tk, 0x1c, 0x20);
      wr(tk, 0x1d, f & 0xff);
      wr(tk, 0x1e, 0x80 | ((f >> 8) & 0x07));
    }

    // CH4: Drums (DMG LFSR kick / snare / metallic / crisp hi-hat)
    const hit = roles.drumHits?.[s];
    if (hit) {
      const metalBit = hit.kind === "metal" || tp.drums.metallic ? 0x08 : 0x00;
      if (hit.kind === "kick") {
        wr(tk, 0x20, 0x20);
        wr(tk, 0x21, 0xd1);
        wr(tk, 0x22, 0x65 | metalBit);
        wr(tk, 0x23, 0x80);
      } else if (hit.kind === "snare") {
        wr(tk, 0x20, 0x18);
        wr(tk, 0x21, 0xe2);
        wr(tk, 0x22, 0x33 | metalBit);
        wr(tk, 0x23, 0x80);
      } else if (hit.kind === "metal") {
        wr(tk, 0x20, 0x24);
        wr(tk, 0x21, 0xb1);
        wr(tk, 0x22, 0x2a);
        wr(tk, 0x23, 0x80);
      } else {
        wr(tk, 0x20, 0x30);
        wr(tk, 0x21, 0x81);
        wr(tk, 0x22, 0x11 | metalBit);
        wr(tk, 0x23, 0x80);
      }
    }
  }

  const out = new Uint8Array(20 + events.length * 8);
  out[0] = 0x47; out[1] = 0x42; out[2] = 0x53; out[3] = 0x54; // "GBST"
  const dv = new DataView(out.buffer);
  dv.setFloat64(4, tickHz, true);
  dv.setUint32(12, totalTicks, true);
  dv.setUint32(16, events.length, true);
  for (let i = 0; i < events.length; i++) {
    const o = 20 + i * 8;
    dv.setUint32(o, events[i][0], true);
    out[o + 4] = events[i][1];
    out[o + 5] = events[i][2];
  }
  return out;
}
