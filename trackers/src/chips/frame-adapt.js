// Universal 60 Hz Frame-Exact Cross-Console Adaptation Engine (src/chips/frame-adapt.js)
// Preserves exact wall-clock timing (60.000 Hz frames, zero BPM/16th-note quantization),
// continuous fractional pitch (freqHz), per-frame amplitude envelopes, retriggers,
// and waveform/timbre character across GB, NES, Genesis, C64 SID, and SMS.

import { Asm6502 } from "./asm-cpu.js";
import {
  clamp,
  flattenChipSong,
  midiToHz,
  normalizeTimbreProfile,
} from "./tracker-core.js";

export const FRAME_HZ = 60;
export const MAX_VOICES = 12;

export const FRAME_WAVE = {
  PULSE_12: 0,
  PULSE_25: 1,
  PULSE_50: 2,
  TRI_SUB: 3,
  SAW_BRIGHT: 4,
  FM_WARM: 5,
  NOISE_KICK: 6,
  NOISE_SNARE: 7,
  NOISE_HAT: 8,
  NOISE_METAL: 9,
};

const GB_TICK_HZ = 59.7275;
const NES_NTSC_CPU_HZ = 1789773;
const SID_NTSC_CLOCK_HZ = 1022727;
const SID_NTSC_FREQ_SCALE = 16777216 / SID_NTSC_CLOCK_HZ;
const GEN_YM_CLOCK_HZ = 7670454;
const PSG_NTSC_CLOCK_HZ = 3579545;

// Noise voices carry the LFSR shift rate (Hz) as their frequency, so every chip can pick its nearest noise color
const NES_NOISE_PERIODS = [4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068];
const NOISE_RATE = {
  [FRAME_WAVE.NOISE_KICK]: 1500,
  [FRAME_WAVE.NOISE_SNARE]: 9000,
  [FRAME_WAVE.NOISE_HAT]: 40000,
  [FRAME_WAVE.NOISE_METAL]: 14000,
};

// DMG Wave RAM 16-byte presets matching source bass timbre
const GB_WAVE_PRESETS = {
  sub: [0x8a, 0xcd, 0xef, 0xff, 0xff, 0xed, 0xcb, 0xa8, 0x64, 0x32, 0x10, 0x00, 0x01, 0x23, 0x46, 0x78],
  saw: [0x00, 0x11, 0x22, 0x34, 0x45, 0x66, 0x78, 0x89, 0xaa, 0xbc, 0xcd, 0xde, 0xef, 0xfe, 0xb7, 0x31],
  pulse: [0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00],
  acid: [0xff, 0xec, 0x96, 0x31, 0x02, 0x6b, 0xfe, 0xa5, 0x10, 0x03, 0x8d, 0xfc, 0x73, 0x10, 0x25, 0x9d],
};

function isNoiseWave(w) {
  return w >= FRAME_WAVE.NOISE_KICK;
}

function dutyToWave(duty) {
  const d = duty & 3;
  if (d === 0) return FRAME_WAVE.PULSE_12;
  if (d === 1) return FRAME_WAVE.PULSE_25;
  return FRAME_WAVE.PULSE_50;
}

function waveToDuty(w) {
  if (w === FRAME_WAVE.PULSE_12) return 0;
  return w === FRAME_WAVE.PULSE_25 || w === FRAME_WAVE.SAW_BRIGHT ? 1 : 2; // 25% has the even overtones of a saw
}

function allocStream(sourceSys, title, bpm, frameCount, voiceCount) {
  const n = Math.max(1, frameCount | 0);
  const total = n * MAX_VOICES;
  return {
    sourceSys: String(sourceSys || "gb"),
    title: String(title || "ADAPTED").slice(0, 31),
    bpm: clamp(Math.round(bpm || 128), 60, 220),
    frameCount: n,
    durationSec: Math.round((n / FRAME_HZ) * 100) / 100,
    voiceCount: clamp(voiceCount | 0, 1, MAX_VOICES),
    freqHz: new Float32Array(total),
    amp: new Uint8Array(total),
    wave: new Uint8Array(total),
    retrig: new Uint8Array(total),
    pan: new Uint8Array(total).fill(3),
    sampleVoice: -1, // voice that plays recorded drums (Genesis DAC, NES DPCM)
  };
}

function writeU32LE(arr, off, val) {
  arr[off] = val & 0xff;
  arr[off + 1] = (val >>> 8) & 0xff;
  arr[off + 2] = (val >>> 16) & 0xff;
  arr[off + 3] = (val >>> 24) & 0xff;
}

function normalizeStreamAmplitudes(stream) {
  const samples = [];
  const total = stream.frameCount * MAX_VOICES;
  for (let i = 0; i < total; i++) {
    const a = stream.amp[i];
    if (a >= 10 && !isNoiseWave(stream.wave[i])) samples.push(a); // loud drums must not make the melody quieter
  }
  if (samples.length < 16) return stream;
  samples.sort((a, b) => a - b);
  const p95 = samples[Math.min(samples.length - 1, Math.floor(samples.length * 0.95))];
  if (p95 >= 175 || p95 <= 8) return stream;
  const gain = Math.min(4, 200 / p95);
  for (let i = 0; i < total; i++) {
    const a = stream.amp[i];
    if (a > 0) stream.amp[i] = Math.min(255, Math.round(a * gain));
  }
  return stream;
}

// Overtone shapes of the waves every target can play
const WAVE_SHAPES = [
  [FRAME_WAVE.PULSE_12, (k) => Math.abs(Math.sin((Math.PI * k) / 8)) / k],
  [FRAME_WAVE.PULSE_25, (k) => Math.abs(Math.sin((Math.PI * k) / 4)) / k],
  [FRAME_WAVE.PULSE_50, (k) => (k % 2) / k],
  [FRAME_WAVE.TRI_SUB, (k) => (k % 2) / (k * k)],
  [FRAME_WAVE.SAW_BRIGHT, (k) => 1 / k],
  [FRAME_WAVE.FM_WARM, (k) => 1 / Math.pow(k, 1.7)],
].map(([wave, at]) => {
  const h = Array.from({ length: 8 }, (_, i) => at(i + 1));
  const norm = Math.hypot(...h);
  return { wave, h: h.map((x) => x / norm) };
});

/** What a Game Boy wave table sounds like: closest standard wave, loudness, and how many cycles the table holds. */
function readWaveTable(ram) {
  const x = Array.from({ length: 32 }, (_, i) => (i & 1 ? ram[i >> 1] & 15 : ram[i >> 1] >> 4));
  const mean = x.reduce((a, b) => a + b, 0) / 32;
  const level = Math.sqrt(x.reduce((a, b) => a + (b - mean) ** 2, 0) / 32) / 7.5;
  const h = [];
  for (let k = 1; k <= 16; k++) {
    let re = 0;
    let im = 0;
    for (let i = 0; i < 32; i++) {
      re += x[i] * Math.cos((2 * Math.PI * k * i) / 32);
      im += x[i] * Math.sin((2 * Math.PI * k * i) / 32);
    }
    h.push(Math.hypot(re, im));
  }
  const total = h.reduce((a, b) => a + b * b, 0) || 1;
  let cycles = 1;
  for (const c of [2, 4]) {
    const inside = h.reduce((a, b, i) => a + ((i + 1) % c === 0 ? b * b : 0), 0);
    if (inside > total * 0.97) cycles = c;
  }
  const own = Array.from({ length: 8 }, (_, i) => h[(i + 1) * cycles - 1] || 0);
  const norm = Math.hypot(...own) || 1;
  let wave = FRAME_WAVE.TRI_SUB;
  let best = Infinity;
  for (const s of WAVE_SHAPES) {
    const d = s.h.reduce((a, b, i) => a + Math.abs(b - own[i] / norm), 0);
    if (d < best) { best = d; wave = s.wave; }
  }
  return { wave, level, cycles };
}

/**
 * Extract an exact 60.000 Hz FrameStream from a Game Boy hardware APU trace (`GBST`).
 * Simulates DMG 64 Hz volume envelopes, PU1 hardware sweep, atomic NR33/NR34 bass period,
 * Wave RAM roughness, NR43 drum classification, and NR51 stereo pan with zero BPM snapping.
 */
export function extractFrameStreamFromGbst(gbstBytes, { title = "GB SONG", bpm = 128, maxSec = 120 } = {}) {
  const bytes = gbstBytes instanceof Uint8Array ? gbstBytes : new Uint8Array(gbstBytes);
  const valid =
    bytes.length >= 20 &&
    bytes[0] === 0x47 &&
    bytes[1] === 0x42 &&
    bytes[2] === 0x53 &&
    bytes[3] === 0x54;
  if (!valid) return allocStream("gb", title, bpm, 60, 4);

  const dv = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const tickHz = dv.getFloat64(4, true) || GB_TICK_HZ;
  const totalTicksRaw = dv.getUint32(12, true) || 0;
  const nEvents = Math.min(dv.getUint32(16, true) || 0, Math.floor((bytes.length - 20) / 8));
  const maxFrames = Math.max(60, Math.round(clamp(maxSec, 5, 180) * FRAME_HZ));
  const frameCount = totalTicksRaw > 0
    ? clamp(Math.ceil((totalTicksRaw / tickHz) * FRAME_HZ), 60, maxFrames)
    : 60;
  const stream = allocStream("gb", title, bpm, frameCount, 4);

  // DMG live register & envelope state
  const reg = new Uint8Array(0x40);
  const waveRam = new Uint8Array(16);
  let waveTable = null;

  const envVol = [0, 0, 0, 0];
  const envPeriod = [0, 0, 0, 0];
  const envDir = [0, 0, 0, 0];
  const envTimer = [0, 0, 0, 0];
  const chEnabled = [false, false, false, false];
  const sweepShadow = { freq: 0, period: 0, shift: 0, neg: false, timer: 0 };
  let envSubTick = 0;

  let evIdx = 0;
  let evOff = 20;
  let nextEvTick = nEvents > 0 ? dv.getUint32(evOff, true) : 0xffffffff;
  const pendingRetrig = [0, 0, 0, 0];
  let gbTick = 0;
  const maxGbTick = Math.ceil((frameCount / FRAME_HZ) * tickHz) + 4;

  const stepEnvelope = (ch) => {
    const p = envPeriod[ch];
    if (p === 0) return;
    envTimer[ch]--;
    if (envTimer[ch] <= 0) {
      envTimer[ch] = p;
      const next = envVol[ch] + (envDir[ch] ? 1 : -1);
      if (next >= 0 && next <= 15) envVol[ch] = next;
    }
  };

  const applyEvent = (r, v) => {
    if (r < 0x40) reg[r] = v;
    if (r >= 0x30 && r < 0x40) {
      waveRam[r - 0x30] = v;
      waveTable = null;
      return;
    }
    if (r === 0x10) {
      sweepShadow.period = (v >> 4) & 7;
      sweepShadow.neg = Boolean(v & 0x08);
      sweepShadow.shift = v & 7;
    } else if (r === 0x12) {
      envDir[0] = (v & 0x08) ? 1 : 0;
      envPeriod[0] = v & 7;
      if ((v & 0xf8) === 0) { chEnabled[0] = false; envVol[0] = 0; }
    } else if (r === 0x14 && (v & 0x80)) {
      const e = reg[0x12];
      envVol[0] = (e >> 4) & 0x0f;
      envDir[0] = (e & 0x08) ? 1 : 0;
      envPeriod[0] = e & 7;
      envTimer[0] = envPeriod[0];
      chEnabled[0] = (e & 0xf8) !== 0;
      sweepShadow.freq = reg[0x13] | ((v & 7) << 8);
      sweepShadow.timer = sweepShadow.period || 8;
      if (chEnabled[0]) pendingRetrig[0] = 1;
    } else if (r === 0x17) {
      envDir[1] = (v & 0x08) ? 1 : 0;
      envPeriod[1] = v & 7;
      if ((v & 0xf8) === 0) { chEnabled[1] = false; envVol[1] = 0; }
    } else if (r === 0x19 && (v & 0x80)) {
      const e = reg[0x17];
      envVol[1] = (e >> 4) & 0x0f;
      envDir[1] = (e & 0x08) ? 1 : 0;
      envPeriod[1] = e & 7;
      envTimer[1] = envPeriod[1];
      chEnabled[1] = (e & 0xf8) !== 0;
      if (chEnabled[1]) pendingRetrig[1] = 1;
    } else if (r === 0x1a) {
      if ((v & 0x80) === 0) chEnabled[2] = false;
    } else if (r === 0x1e && (v & 0x80)) {
      chEnabled[2] = Boolean(reg[0x1a] & 0x80) && Boolean(reg[0x1c] & 0x60);
      if (chEnabled[2]) pendingRetrig[2] = 1;
    } else if (r === 0x21) {
      envDir[3] = (v & 0x08) ? 1 : 0;
      envPeriod[3] = v & 7;
      if ((v & 0xf8) === 0) { chEnabled[3] = false; envVol[3] = 0; }
    } else if (r === 0x23 && (v & 0x80)) {
      const e = reg[0x21];
      envVol[3] = (e >> 4) & 0x0f;
      envDir[3] = (e & 0x08) ? 1 : 0;
      envPeriod[3] = e & 7;
      envTimer[3] = envPeriod[3];
      chEnabled[3] = (e & 0xf8) !== 0;
      if (chEnabled[3]) pendingRetrig[3] = 1;
    }
  };

  for (let f = 0; f < frameCount; f++) {
    const targetTick = Math.min(maxGbTick, Math.round((f * tickHz) / FRAME_HZ));
    while (gbTick <= targetTick) {
      while (evIdx < nEvents && nextEvTick <= gbTick) {
        applyEvent(bytes[evOff + 4], bytes[evOff + 5]);
        evIdx++;
        evOff += 8;
        nextEvTick = evIdx < nEvents ? dv.getUint32(evOff, true) : 0xffffffff;
      }
      // Step 64 Hz DMG envelope approximately every frame (59.73 -> 64 Hz) + PU1 sweep
      envSubTick += 64;
      while (envSubTick >= tickHz) {
        envSubTick -= tickHz;
        stepEnvelope(0);
        stepEnvelope(1);
        stepEnvelope(3);
      }
      if (sweepShadow.period > 0 && sweepShadow.shift > 0 && chEnabled[0]) {
        // Approximate 128 Hz sweep gently every 0.5 frame
        for (let k = 0; k < 2; k++) {
          sweepShadow.timer--;
          if (sweepShadow.timer <= 0) {
            sweepShadow.timer = sweepShadow.period;
            const delta = sweepShadow.freq >> sweepShadow.shift;
            const next = sweepShadow.neg ? sweepShadow.freq - delta : sweepShadow.freq + delta;
            if (next >= 2048) { chEnabled[0] = false; break; }
            if (next >= 0) {
              sweepShadow.freq = next;
              reg[0x13] = next & 0xff;
              reg[0x14] = (reg[0x14] & 0xf8) | ((next >> 8) & 7);
            }
          }
        }
      }
      gbTick++;
    }

    const base = f * MAX_VOICES;
    const nr51 = reg[0x25] || 0xff;
    const panFor = (ch) => ((nr51 & (1 << ch)) ? 2 : 0) | ((nr51 & (1 << (ch + 4))) ? 1 : 0);

    // Voice 0: PU1
    const pu1Per = reg[0x13] | ((reg[0x14] & 7) << 8);
    if (chEnabled[0] && envVol[0] > 0 && pu1Per < 2048) {
      stream.freqHz[base] = 131072 / (2048 - pu1Per);
      stream.amp[base] = Math.round((envVol[0] / 15) * 255);
      stream.wave[base] = dutyToWave((reg[0x11] >> 6) & 3);
      stream.retrig[base] = pendingRetrig[0];
      stream.pan[base] = panFor(0) || 3;
    }

    // Voice 1: PU2
    const pu2Per = reg[0x18] | ((reg[0x19] & 7) << 8);
    if (chEnabled[1] && envVol[1] > 0 && pu2Per < 2048) {
      stream.freqHz[base + 1] = 131072 / (2048 - pu2Per);
      stream.amp[base + 1] = Math.round((envVol[1] / 15) * 255);
      stream.wave[base + 1] = dutyToWave((reg[0x16] >> 6) & 3);
      stream.retrig[base + 1] = pendingRetrig[1];
      stream.pan[base + 1] = panFor(1) || 3;
    }

    // Voice 2: WAV
    const wavPer = reg[0x1d] | ((reg[0x1e] & 7) << 8);
    const wavCode = (reg[0x1c] >> 5) & 3;
    const wavAmp = wavCode === 1 ? 255 : wavCode === 2 ? 128 : wavCode === 3 ? 64 : 0;
    if ((reg[0x1a] & 0x80) && chEnabled[2] && wavAmp > 0 && wavPer < 2048) {
      waveTable ||= readWaveTable(waveRam);
      stream.freqHz[base + 2] = (65536 / (2048 - wavPer)) * waveTable.cycles;
      stream.amp[base + 2] = Math.min(255, Math.round(wavAmp * waveTable.level));
      stream.wave[base + 2] = waveTable.wave;
      stream.retrig[base + 2] = pendingRetrig[2];
      stream.pan[base + 2] = panFor(2) || 3;
    }

    // Voice 3: NOI
    if (chEnabled[3] && envVol[3] > 0) {
      const nr43 = reg[0x22];
      const nFreq = 524288 / ((nr43 & 7) || 0.5) / (1 << (((nr43 >> 4) & 0x0f) + 1));
      const nWave = nr43 & 0x08
        ? FRAME_WAVE.NOISE_METAL
        : nFreq <= 2500 ? FRAME_WAVE.NOISE_KICK : nFreq <= 20000 ? FRAME_WAVE.NOISE_SNARE : FRAME_WAVE.NOISE_HAT;
      stream.freqHz[base + 3] = nFreq;
      stream.amp[base + 3] = Math.round((envVol[3] / 15) * 235);
      stream.wave[base + 3] = nWave;
      stream.retrig[base + 3] = pendingRetrig[3];
      stream.pan[base + 3] = panFor(3) || 3;
    }

    pendingRetrig[0] = 0;
    pendingRetrig[1] = 0;
    pendingRetrig[2] = 0;
    pendingRetrig[3] = 0;
  }

  // Game Boy drivers re-trigger a voice just to change its volume or bend its pitch: only keep real note starts
  for (let v = 0; v < 4; v++) {
    for (let f = 1; f < frameCount; f++) {
      const i = f * MAX_VOICES + v;
      const p = i - MAX_VOICES;
      if (!stream.retrig[i] || stream.amp[p] < 8) continue;
      const moved = Math.abs(Math.log2(stream.freqHz[i] / stream.freqHz[p])) > 0.04;
      if (stream.amp[i] < stream.amp[p] + (moved ? 10 : 30)) stream.retrig[i] = 0;
    }
  }
  return normalizeStreamAmplitudes(stream);
}

/**
 * Expand a decoded LSDj song or flat/hierarchical ChipSong into an exact 60.000 Hz FrameStream
 * using floating-point step boundaries so tempo never drifts across consoles.
 */
export function extractFrameStreamFromChipSong(source, { maxSec = 120 } = {}) {
  const bpm = clamp(Number(source?.bpm) || 128, 60, 220);
  const title = source?.title || "UNTITLED";
  const tp = normalizeTimbreProfile(source?.timbreProfile);
  const sys = source?.sys || "gb";

  let chArrays = [];
  if (Array.isArray(source?.chanSteps)) {
    chArrays = source.chanSteps.map((steps, i) => ({
      role: i === 0 ? "lead" : i === 1 ? "harmony" : i === 2 ? "bass" : "drums",
      steps,
    }));
  } else {
    chArrays = flattenChipSong(source).map((c) => ({ role: c.role || "lead", steps: c.steps || [] }));
  }
  const totalSteps = Math.max(16, chArrays[0]?.steps?.length || 64);
  const totalFramesRaw = Math.round((totalSteps * 3600) / (bpm * 4));
  const maxFrames = Math.max(60, Math.round(clamp(maxSec, 5, 180) * FRAME_HZ));
  const frameCount = clamp(totalFramesRaw, 60, maxFrames);
  const voiceCount = Math.min(MAX_VOICES, Math.max(1, chArrays.length));
  const stream = allocStream(sys, title, bpm, frameCount, voiceCount);

  const envAmp = (style, age, maxAmp, isDrum) => {
    if (isDrum) return Math.max(0, Math.round(maxAmp * Math.exp(-age * 0.36)));
    if (style === "pluck") return Math.max(0, Math.round(maxAmp * Math.exp(-age * 0.22)));
    if (style === "sustain") return Math.max(Math.round(maxAmp * 0.78), Math.round(maxAmp * Math.exp(-age * 0.03)));
    return Math.max(Math.round(maxAmp * 0.35), Math.round(maxAmp * Math.exp(-age * 0.09)));
  };

  for (let v = 0; v < voiceCount; v++) {
    const ch = chArrays[v];
    const role = ch.role;
    const isDrum = role === "drums" || role === "dpcm" || role === "dac" || role === "hats";
    const steps = ch.steps;
    let activeMidi = 0;
    let activeWave = FRAME_WAVE.PULSE_50;
    let activeArp = null;
    let noteAge = 0;
    let noteMaxAmp = isDrum ? 235 : role === "harmony" || role === "pad" ? 185 : 225;
    let noteEnvStyle = role === "lead" ? tp.lead.envStyle : role === "bass" ? tp.bass.envStyle : tp.harmony.envStyle;
    if (sys === "gen" && !isDrum) activeWave = role === "bass" && tp.bass.waveStyle === "sub" ? FRAME_WAVE.TRI_SUB : FRAME_WAVE.FM_WARM;
    else if (sys === "sid" && !isDrum) {
      activeWave = role === "bass"
        ? (tp.bass.waveStyle === "sub" ? FRAME_WAVE.TRI_SUB : FRAME_WAVE.SAW_BRIGHT)
        : (tp.lead.waveStyle === "saw" ? FRAME_WAVE.SAW_BRIGHT : dutyToWave(tp.lead.duty));
    } else if (!isDrum) {
      activeWave = role === "bass"
        ? (tp.bass.waveStyle === "saw" || tp.bass.waveStyle === "acid" ? FRAME_WAVE.SAW_BRIGHT : FRAME_WAVE.TRI_SUB)
        : role === "harmony" || role === "pad" ? dutyToWave(tp.harmony.duty) : dutyToWave(tp.lead.duty);
    }

    for (let s = 0; s < totalSteps; s++) {
      const f0 = Math.round((s * 3600) / (bpm * 4));
      const f1 = Math.min(frameCount, Math.round(((s + 1) * 3600) / (bpm * 4)));
      if (f0 >= frameCount) break;
      const ev = steps[s];
      let retrigThisStep = 0;

      if (ev && (ev.kill || ev.fxCmd === "K")) {
        activeMidi = 0;
        activeArp = null;
      } else if (ev && ev.midi > 0) {
        const pOff = ev.fxCmd === "P" ? (ev.fxVal > 127 ? ev.fxVal - 256 : ev.fxVal) : 0;
        activeMidi = clamp(ev.midi + pOff, 24, 96);
        activeArp = ev.fxCmd === "C" && ev.fxVal > 0 ? [0, (ev.fxVal >> 4) & 0x0f, ev.fxVal & 0x0f] : null;
        noteAge = 0;
        retrigThisStep = 1;
        if (isDrum) {
          const dk = ev.drumKind || (ev.midi <= 38 ? "kick" : ev.midi <= 50 ? "snare" : ev.midi <= 55 ? "metal" : "hat");
          activeWave = dk === "kick"
            ? FRAME_WAVE.NOISE_KICK
            : dk === "snare"
              ? FRAME_WAVE.NOISE_SNARE
              : dk === "metal"
                ? FRAME_WAVE.NOISE_METAL
                : FRAME_WAVE.NOISE_HAT;
        }
      }

      for (let f = f0; f < f1; f++) {
        if (activeMidi > 0) {
          const idx = f * MAX_VOICES + v;
          const a = envAmp(noteEnvStyle, noteAge, noteMaxAmp, isDrum);
          if (a >= 6) {
            let hz = midiToHz(activeMidi);
            if (!isDrum && activeArp) {
              hz = midiToHz(clamp(activeMidi + activeArp[noteAge % activeArp.length], 24, 96));
            }
            if (isDrum) hz = NOISE_RATE[activeWave];
            stream.freqHz[idx] = hz;
            stream.amp[idx] = a;
            stream.wave[idx] = activeWave;
            stream.retrig[idx] = f === f0 ? retrigThisStep : 0;
          }
          noteAge++;
        }
      }
    }
  }

  return normalizeStreamAmplitudes(stream);
}

/**
 * Turn the voices decoded by web/emu-worker.js ("extract-timeline") into a canonical 60 Hz FrameStream.
 */
export function extractFrameStreamFromEmu(extracted) {
  const frames = Math.max(1, extracted?.frames | 0);
  const stride = extracted?.stride | 0;
  const nv = clamp(extracted?.voiceCount | 0, 1, MAX_VOICES);
  const { amps, freqs, waves, retrigs } = extracted || {};
  const stream = allocStream(extracted?.sys || "nes", extracted?.title || "ADAPTED", clamp(Number(extracted?.bpm) || 128, 60, 220), frames, nv);
  if (!stride || !amps || !freqs || !waves || !retrigs) return stream;
  stream.sampleVoice = extracted.sampleVoice ?? -1;
  for (let f = 0; f < frames; f++) {
    for (let c = 0; c < nv; c++) {
      const src = f * stride + c;
      const dst = f * MAX_VOICES + c;
      const hz = freqs[src];
      if (amps[src] < 8 || !(hz >= 20) || (!isNoiseWave(waves[src]) && hz > 12000)) continue;
      stream.amp[dst] = amps[src];
      stream.freqHz[dst] = hz;
      stream.wave[dst] = waves[src];
      stream.retrig[dst] = retrigs[src];
    }
  }
  // A song can restart a voice just before it sets the new pitch: never let a note begin on the previous one's pitch
  const same = (a, b) => Math.abs(Math.log2(a / b)) < 0.01;
  for (let c = 0; c < nv; c++) {
    for (let f = 1; f + 1 < frames; f++) {
      const i = f * MAX_VOICES + c;
      const next = i + MAX_VOICES;
      const prev = i - MAX_VOICES;
      if (!stream.retrig[i] || !stream.freqHz[next] || !stream.freqHz[prev] || isNoiseWave(stream.wave[i]) || isNoiseWave(stream.wave[next])) continue;
      if (same(stream.freqHz[i], stream.freqHz[prev]) && !same(stream.freqHz[i], stream.freqHz[next])) {
        stream.freqHz[i] = stream.freqHz[next];
        stream.wave[i] = stream.wave[next];
        if (stream.retrig[next]) stream.retrig[next] = 0;
      }
    }
  }
  return normalizeStreamAmplitudes(stream);
}

// ============================================================
// Notes and voice assignment (shared by every target)
// ============================================================
const BASS_HZ = 200;

/** Split every melodic voice into notes: a note ends at silence, at a new attack, or when the voice turns to noise. */
function findNotes(stream) {
  const notes = [];
  const pitches = [];
  for (let v = 0; v < stream.voiceCount; v++) {
    let note = null;
    let sum = 0;
    const waves = new Uint16Array(6);
    const close = (end) => {
      if (!note) return;
      note.end = end;
      note.amp = sum / (end - note.start);
      pitches.sort((a, b) => a - b);
      note.hz = pitches[pitches.length >> 1];
      note.wave = waves.indexOf(Math.max(...waves));
      notes.push(note);
      note = null;
    };
    for (let f = 0; f < stream.frameCount; f++) {
      const i = f * MAX_VOICES + v;
      if (stream.amp[i] < 8 || isNoiseWave(stream.wave[i])) { close(f); continue; }
      if (stream.retrig[i]) close(f);
      if (!note) {
        note = { v, start: f, end: f, hz: 0, amp: 0, peak: 0, wave: 0, rank: 0, doubles: null };
        sum = 0;
        pitches.length = 0;
        waves.fill(0);
      }
      sum += stream.amp[i];
      note.peak = Math.max(note.peak, stream.amp[i]);
      pitches.push(stream.freqHz[i]);
      waves[stream.wave[i]]++;
    }
    close(stream.frameCount);
  }
  // How much a note matters: its own loudness, and how prominent its voice is in the surrounding 4 seconds
  const block = 30;
  const blocks = Math.ceil(stream.frameCount / block);
  const loud = new Float32Array(blocks * MAX_VOICES);
  for (const n of notes) {
    for (let f = n.start; f < n.end; f++) loud[Math.floor(f / block) * MAX_VOICES + n.v] += stream.amp[f * MAX_VOICES + n.v] / block;
  }
  for (const n of notes) {
    const b = Math.floor(n.start / block);
    let near = 0;
    let cnt = 0;
    for (let k = Math.max(0, b - 4); k <= Math.min(blocks - 1, b + 4); k++) { near += loud[k * MAX_VOICES + n.v]; cnt++; }
    n.rank = (0.5 * n.amp + 0.5 * (near / cnt)) * (n.hz >= 180 && n.hz <= 2000 ? 1.15 : 1);
  }
  return notes.sort((a, b) => a.start - b.start || b.rank - a.rank);
}

/**
 * Give every note a hardware voice and keep it there until the note ends. A note may only take a busy voice when it
 * starts, and only from a clearly less important one, so voices never flip back and forth inside a note.
 * `bass` names the voice reserved for low notes (or -1). Returns one note (or null) per frame and hardware voice.
 */
function assignVoices(stream, slots, bass, bassMinAmp = 0) {
  const notes = findNotes(stream);
  const out = new Array(stream.frameCount * slots).fill(null);
  const now = new Array(slots).fill(null);
  const last = new Array(slots).fill(-1); // source voice last heard on each hardware voice
  const freeSince = new Array(slots).fill(-99);
  const bassy = (n) => bass >= 0 && n.hz < BASS_HZ && n.amp >= bassMinAmp;
  const nextBass = new Int32Array(stream.frameCount + 1).fill(1 << 30);
  for (const n of notes) if (bassy(n)) nextBass[n.start] = n.start;
  for (let f = stream.frameCount - 1; f >= 0; f--) nextBass[f] = Math.min(nextBass[f], nextBass[f + 1]);
  let waiting = [];
  let ni = 0;

  const place = (n, f, fresh) => {
    if (bassy(n)) {
      const cur = now[bass];
      if (!cur || (fresh && n.hz < cur.hz * 0.9 && n.rank > cur.rank * 0.5)) {
        if (cur) waiting.push(cur);
        return bass;
      }
    }
    // A louder voice already plays this exact pitch: doubling it would waste a voice
    if (slots < 6) {
      const twin = now.find((o) => o && Math.abs(Math.log2(o.hz / n.hz)) < 0.03 && o.rank >= n.rank * 0.8);
      if (twin) {
        if (fresh) (twin.doubles ||= []).push(n); // heard as extra loudness on that voice instead
        return -1;
      }
    }
    let best = -1;
    let bestScore = -1;
    for (let s = 0; s < slots; s++) {
      if (now[s]) continue;
      if (s === bass && (nextBass[f] < Math.min(n.end, f + 90) || n.amp < bassMinAmp)) continue;
      if (!fresh && f - freeSince[s] < 8) continue;
      const score = (last[s] === n.v ? 1000 : 0) + (s === bass ? -50 : 0) + Math.min(40, f - freeSince[s]);
      if (score > bestScore) { best = s; bestScore = score; }
    }
    if (best >= 0 || !fresh) return best;
    let victim = -1;
    for (let s = 0; s < slots; s++) if (s !== bass && (victim < 0 || now[s].rank < now[victim].rank)) victim = s;
    if (victim < 0) return -1;
    const old = now[victim];
    const faded = stream.amp[f * MAX_VOICES + old.v] < stream.amp[f * MAX_VOICES + n.v] * 0.4;
    if (n.rank > old.rank * (faded ? 0.8 : 1.25)) { waiting.push(old); return victim; }
    return -1;
  };

  for (let f = 0; f < stream.frameCount; f++) {
    for (let s = 0; s < slots; s++) if (now[s] && now[s].end <= f) { now[s] = null; freeSince[s] = f; }
    while (ni < notes.length && notes[ni].start === f) {
      const n = notes[ni++];
      const s = place(n, f, true);
      if (s >= 0) { now[s] = n; last[s] = n.v; } else waiting.push(n);
    }
    if (waiting.length) {
      waiting = waiting.filter((n) => n.end - f >= 15);
      waiting.sort((a, b) => b.rank - a.rank);
      waiting = waiting.filter((n) => {
        const s = place(n, f, false);
        if (s < 0) return true;
        now[s] = n;
        last[s] = n.v;
        return false;
      });
    }
    for (let s = 0; s < slots; s++) out[f * slots + s] = now[s];
  }

  /** What hardware voice `s` plays in frame `f`: null, or level, pitch and timbre, and whether a note starts here. */
  return (s, f) => {
    const n = out[f * slots + s];
    if (!n) return null;
    const i = f * MAX_VOICES + n.v;
    const wave = stream.wave[i];
    let amp = stream.amp[i];
    if (n.doubles) {
      let power = amp * amp;
      for (const d of n.doubles) if (f >= d.start && f < d.end) power += stream.amp[f * MAX_VOICES + d.v] ** 2;
      amp = Math.min(255, Math.sqrt(power));
    }
    return { note: n, v: n.v, hz: stream.freqHz[i], amp, wave: wave <= FRAME_WAVE.PULSE_50 ? wave : n.wave, start: f === n.start || f === 0 || out[(f - 1) * slots + s] !== n };
  };
}

// A recorded kick is a low thump, which a noise voice cannot play: a tone voice sweeps down instead, as games did
const THUMP_HZ = [165, 120, 90, 70, 58, 50];
const THUMP_LEVEL = [1, 1, 0.8, 0.6, 0.42, 0.3];

/**
 * The drum to play in each frame. `which`: "noise" for noise voices, "sample" for recorded drums, "all" for both.
 * Recorded drums ring on far longer than a noise voice should hiss, so they are cut to short bursts.
 * With `thump`, recorded kicks leave the noise voice free and come back as `.thump`: per frame null or { hz, amp, start }.
 */
function findDrums(stream, which, thump = false) {
  const out = new Array(stream.frameCount).fill(null);
  out.thump = new Array(stream.frameCount).fill(null);
  const sv = stream.sampleVoice;
  // Recorded drums: level per frame after shortening, 0 when the hit is over
  const shaped = new Float32Array(stream.frameCount);
  if (sv >= 0 && which !== "noise") {
    for (let f = 0; f < stream.frameCount; f++) {
      const i = f * MAX_VOICES + sv;
      if (stream.amp[i] < 10 || !isNoiseWave(stream.wave[i]) || !stream.retrig[i]) continue;
      let end = f + 1;
      while (end < stream.frameCount && stream.amp[end * MAX_VOICES + sv] >= 10 && !stream.retrig[end * MAX_VOICES + sv]) end++;
      const wave = stream.wave[i];
      let peak = 0;
      for (let k = f; k < Math.min(end, f + 3); k++) peak = Math.max(peak, stream.amp[k * MAX_VOICES + sv]);
      if (wave === FRAME_WAVE.NOISE_KICK && thump) {
        for (let k = 0; k < THUMP_HZ.length && f + k < stream.frameCount; k++) out.thump[f + k] = { hz: THUMP_HZ[k], amp: peak * THUMP_LEVEL[k], start: k === 0 };
      } else {
        const [len, fall] = wave === FRAME_WAVE.NOISE_KICK ? [3, 0.55] : wave === FRAME_WAVE.NOISE_SNARE ? [9, 0.78] : [4, 0.6];
        for (let k = 0; k < len && f + k < end; k++) shaped[f + k] = Math.min(stream.amp[(f + k) * MAX_VOICES + sv], peak * Math.pow(fall, Math.max(0, k - 1)));
      }
      f = end - 1;
    }
  }
  let cur = -1;
  for (let f = 0; f < stream.frameCount; f++) {
    let best = -1;
    let bestScore = 0;
    let bestAmp = 0;
    for (let v = 0; v < stream.voiceCount; v++) {
      const i = f * MAX_VOICES + v;
      if (!isNoiseWave(stream.wave[i])) continue;
      if (which === "noise" ? v === sv : which === "sample" && v !== sv) continue;
      const amp = v === sv ? shaped[f] : stream.amp[i];
      if (amp < 10) continue;
      const score = amp * (stream.retrig[i] ? 1.4 : 1) * (v === cur ? 1.3 : 1);
      if (score > bestScore) { best = v; bestScore = score; bestAmp = amp; }
    }
    if (best < 0) { cur = -1; continue; }
    const i = f * MAX_VOICES + best;
    out[f] = { wave: stream.wave[i], rate: stream.freqHz[i], amp: bestAmp, start: Boolean(stream.retrig[i]) || best !== cur };
    cur = best;
  }
  return out;
}

/**
 * The voice that gives way to each kick: an idle one, else the least important one that is not playing the bass.
 * Returns, per frame, a voice from `slots` or -1. `taken(s, f)` marks voices that are not available.
 */
function placeThumps(stream, voice, slots, thump, taken = () => false) {
  const out = new Int8Array(stream.frameCount).fill(-1);
  for (let f = 0; f < stream.frameCount; f++) {
    if (!thump[f]?.start) continue;
    let end = f + 1;
    while (end < stream.frameCount && thump[end] && !thump[end].start) end++;
    let best = -1;
    let bestCost = Infinity;
    for (const s of slots) {
      let free = true;
      let idle = true;
      for (let k = f; k < end; k++) {
        if (taken(s, k)) free = false;
        if (voice(s, k)) idle = false;
      }
      if (!free) continue;
      const v = voice(s, f);
      const cost = idle ? -1 : !v ? 0 : v.note.rank * (v.start ? 1.6 : 1) * (v.note.hz < BASS_HZ ? 1000 : 1);
      if (cost < bestCost) { best = s; bestCost = cost; }
    }
    for (let k = f; k < end; k++) out[k] = best;
  }
  return out;
}

/** The same song at another frame rate (consoles do not all run at exactly 60 Hz, and the difference adds up). */
function retime(stream, fps) {
  const n = Math.max(1, Math.round((stream.frameCount * fps) / FRAME_HZ));
  const out = { ...stream, frameCount: n };
  for (const key of ["freqHz", "amp", "wave", "retrig", "pan"]) out[key] = new stream[key].constructor(n * MAX_VOICES);
  let from = 0;
  for (let k = 0; k < n; k++) {
    const f = Math.min(stream.frameCount - 1, Math.round((k * FRAME_HZ) / fps));
    for (const key of ["freqHz", "amp", "wave", "pan"]) out[key].set(stream[key].subarray(f * MAX_VOICES, (f + 1) * MAX_VOICES), k * MAX_VOICES);
    for (; from <= f; from++) for (let v = 0; v < MAX_VOICES; v++) if (stream.retrig[from * MAX_VOICES + v]) out.retrig[k * MAX_VOICES + v] = 1;
  }
  return out;
}

/** Round a level to hardware steps without fluttering between two of them. */
function steady(prev, exact, fresh, slack = 0.7) {
  return !fresh && prev > 0 && Math.abs(exact - prev) < slack ? prev : Math.round(exact);
}

function nearestIndex(list, value) {
  let best = 0;
  for (let i = 1; i < list.length; i++) if (Math.abs(Math.log(list[i] / value)) < Math.abs(Math.log(list[best] / value))) best = i;
  return best;
}

function pickDominantBassWave(stream) {
  let sub = 0;
  let saw = 0;
  let pulse = 0;
  const total = stream.frameCount * MAX_VOICES;
  for (let i = 0; i < total; i++) {
    if (stream.amp[i] < 16 || stream.freqHz[i] >= 240 || stream.freqHz[i] < 25) continue;
    const w = stream.wave[i];
    if (w === FRAME_WAVE.TRI_SUB) sub++;
    else if (w === FRAME_WAVE.SAW_BRIGHT) saw++;
    else if (w <= FRAME_WAVE.PULSE_50) pulse++;
  }
  if (saw > sub && saw > pulse) return "saw";
  if (pulse > sub && pulse > saw) return "pulse";
  return "sub";
}

// ============================================================
// Target 1: Game Boy DMG-01 59.7275 Hz GBST Register Stream
// ============================================================
const GB_NOISE_CODES = [];
const GB_NOISE_RATES = [];
for (let shift = 0; shift < 12; shift++) {
  for (const div of shift === 0 ? [0, 1, 2, 3] : [2, 3]) {
    GB_NOISE_CODES.push((shift << 4) | div);
    GB_NOISE_RATES.push(524288 / (div || 0.5) / (1 << (shift + 1)));
  }
}

// Levels are "as loud as a square wave of this amplitude". On a pulse voice, softer waves are turned down a little,
// because the overtones the pulse adds make it stand out more.
function toneGain(wave) {
  return wave === FRAME_WAVE.TRI_SUB ? 0.72 : wave === FRAME_WAVE.FM_WARM ? 0.85 : 1;
}

function compileFrameStreamToGb(stream) {
  const totalTicks = Math.max(1, Math.round((stream.frameCount * GB_TICK_HZ) / FRAME_HZ));
  const events = [];
  const wr = (tick, reg, val) => events.push([tick, reg & 0xff, val & 0xff]);

  wr(0, 0x26, 0x80);
  wr(0, 0x24, 0x44); // 5/8 master volume: as loud as the other consoles
  wr(0, 0x25, 0xff);
  wr(0, 0x1a, 0x00);
  const waveKind = pickDominantBassWave(stream);
  const waveBytes = GB_WAVE_PRESETS[waveKind] || GB_WAVE_PRESETS.sub;
  // The console's outputs rest at the bottom of their range, not the middle, so every change of level also moves
  // the whole signal up or down: a pop. The wave channel is kept centred instead: quieter notes use a smaller
  // waveform around the middle (not the volume shift, which pushes it to the bottom), and silence switches it off,
  // which rests at the middle too.
  const waveAt = (lv) => {
    const k = lv === 3 ? 1 : lv === 2 ? 0.5 : 0.25;
    const nib = (n) => clamp(Math.round(7.5 + (n - 7.5) * k), 0, 15);
    return waveBytes.map((b) => (nib(b >> 4) << 4) | nib(b & 15));
  };
  wr(0, 0x1c, 0x20);

  const voice = assignVoices(stream, 3, 2);
  const drums = findDrums(stream, "all", true);
  const thumpOn = placeThumps(stream, voice, [0, 1], drums.thump);
  const vol = [0, 0, 0, 0];
  const per = [-1, -1, -1];
  const duty = [-1, -1];
  let noiseReg = -1;
  let waveLevel = 0;

  for (let f = 0; f < stream.frameCount; f++) {
    const tk = Math.min(totalTicks - 1, Math.round((f * GB_TICK_HZ) / FRAME_HZ));

    // PU1 and PU2. Re-triggering does not restart the waveform, so it is safe to use for every volume change.
    for (let s = 0; s < 2; s++) {
      const reg = s === 0 ? 0x10 : 0x15;
      const th = thumpOn[f] === s ? drums.thump[f] : null;
      const v = th ? { ...th, wave: FRAME_WAVE.PULSE_50 } : voice(s, f);
      if (!v) {
        // Silent but still switched on: the output stays at the bottom, where the next note starts from
        if (vol[s] > 0) {
          wr(tk, reg + 2, 0x08);
          wr(tk, reg + 4, 0x80 | (per[s] >> 8));
        }
        vol[s] = 0;
        continue;
      }
      const p = clamp(Math.round(2048 - 131072 / v.hz), 0, 2047);
      const d = waveToDuty(v.wave);
      const lv = clamp(steady(vol[s], (v.amp * toneGain(v.wave)) / 17, v.start), 1, 15);
      if (d !== duty[s]) wr(tk, reg + 1, d << 6);
      if (lv !== vol[s]) wr(tk, reg + 2, lv << 4);
      if ((p & 0xff) !== (per[s] & 0xff) || per[s] < 0) wr(tk, reg + 3, p & 0xff);
      if (lv !== vol[s]) wr(tk, reg + 4, 0x80 | (p >> 8));
      else if (p >> 8 !== per[s] >> 8) wr(tk, reg + 4, p >> 8);
      duty[s] = d;
      vol[s] = lv;
      per[s] = p;
    }

    // WAV: four levels only
    const b = voice(2, f);
    if (!b) {
      if (vol[2] > 0) wr(tk, 0x1a, 0x00);
      vol[2] = 0;
    } else {
      const p = clamp(Math.round(2048 - 65536 / b.hz), 0, 2047);
      const edge = vol[2] === 3 ? 160 : vol[2] === 2 ? 200 : 180;
      const lv = b.amp >= edge ? 3 : b.amp >= (vol[2] === 1 ? 100 : 80) ? 2 : 1;
      if (lv !== waveLevel) {
        const bytes = waveAt(lv);
        for (let i = 0; i < 16; i++) wr(tk, 0x30 + i, bytes[i]);
        waveLevel = lv;
      }
      if ((p & 0xff) !== (per[2] & 0xff) || per[2] < 0) wr(tk, 0x1d, p & 0xff);
      if (vol[2] === 0) {
        wr(tk, 0x1a, 0x80);
        wr(tk, 0x1e, 0x80 | (p >> 8));
      } else if (p >> 8 !== per[2] >> 8) wr(tk, 0x1e, p >> 8);
      vol[2] = lv;
      per[2] = p;
    }

    // NOI
    const dr = drums[f];
    if (!dr) {
      if (vol[3] > 0) { wr(tk, 0x21, 0x08); wr(tk, 0x23, 0x80); }
      vol[3] = 0;
    } else {
      const lv = clamp(steady(vol[3], dr.amp / 17, dr.start), 1, 15);
      const nr43 = GB_NOISE_CODES[nearestIndex(GB_NOISE_RATES, dr.rate)] | (dr.wave === FRAME_WAVE.NOISE_METAL ? 8 : 0);
      if (nr43 !== noiseReg) wr(tk, 0x22, nr43);
      if (lv !== vol[3]) { wr(tk, 0x21, lv << 4); wr(tk, 0x23, 0x80); }
      noiseReg = nr43;
      vol[3] = lv;
    }
  }

  const out = new Uint8Array(20 + events.length * 8);
  out[0] = 0x47; out[1] = 0x42; out[2] = 0x53; out[3] = 0x54;
  const dv = new DataView(out.buffer);
  dv.setFloat64(4, GB_TICK_HZ, true);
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

// ============================================================
// Target 2: NES 60 Hz Bankswitched .nsf (RP2A03 + optional MMC5)
// ============================================================
const NES_NOISE_RATES = NES_NOISE_PERIODS.map((p) => NES_NTSC_CPU_HZ / p);

function encode1BitDpcm(samples, byteCount = 257) {
  const out = new Uint8Array(byteCount);
  let level = 64;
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

function buildCompactDpcmBank() {
  const bank = new Uint8Array(4096);
  const n = 257 * 8;
  const kick = new Float32Array(n);
  let ph = 0;
  for (let i = 0; i < n; i++) {
    const t = i / n;
    ph += (2 * Math.PI * (180 * Math.pow(0.20, t))) / 16760;
    kick[i] = Math.sin(ph) * Math.pow(1 - t, 1.35);
  }
  const snare = new Float32Array(n);
  let lfsr = 0xace1;
  for (let i = 0; i < n; i++) {
    const t = i / n;
    lfsr = (lfsr >> 1) ^ (-(lfsr & 1) & 0xb400);
    const noi = (lfsr & 1) ? 0.72 : -0.72;
    const body = Math.sin((2 * Math.PI * 205 * i) / 16760) * Math.pow(1 - t, 2.5);
    snare[i] = (noi * 0.65 + body * 0.45) * Math.pow(1 - t, 1.45);
  }
  bank.set(encode1BitDpcm(kick, 257), 0); // $C000 ($4012=0x00)
  bank.set(encode1BitDpcm(snare, 257), 320); // $C140 ($4012=0x05)
  return bank;
}

function compileFrameStreamToNes(source) {
  const stream = retime(source, 1e6 / 16671); // the play rate written in the header below
  // Check if the stream ever has > 3 simultaneous tonal voices -> enable MMC5 Pulse 1+2 ($5000-$5007)
  let maxPoly = 0;
  for (let f = 0; f < stream.frameCount; f++) {
    const base = f * MAX_VOICES;
    let cnt = 0;
    for (let v = 0; v < stream.voiceCount; v++) {
      if (stream.amp[base + v] >= 20 && !isNoiseWave(stream.wave[base + v])) cnt++;
    }
    if (cnt > maxPoly) maxPoly = cnt;
  }
  const useMmc5 = maxPoly > 3;
  const tonalSlots = useMmc5 ? 5 : 3;
  const bassSlot = tonalSlots - 1;

  const banks = [];
  let curBank = [];
  const flushBank = (opcode) => {
    curBank.push(opcode);
    const padded = new Uint8Array(4096);
    padded.set(curBank);
    banks.push(padded);
    curBank = [];
  };
  const pushFrameCmds = (cmds) => {
    if (curBank.length + cmds.length + 2 > 4096) {
      flushBank(0xfd); // next bank
    }
    for (let i = 0; i < cmds.length; i++) curBank.push(cmds[i]);
  };

  const voice = assignVoices(stream, tonalSlots, bassSlot, 90); // the triangle has a single, loud level
  const noise = findDrums(stream, "noise");
  const samples = findDrums(stream, "sample");
  const prevRegs = new Int16Array(0x40).fill(-1);
  const prevHi = new Int16Array(5).fill(-1);
  const prevVol = new Uint8Array(5);
  // Writing the high timer byte restarts the waveform (a click), so vibrato that only just crosses it is held back
  const timerFor = (s, v, divider) => {
    const t = clamp(Math.round(NES_NTSC_CPU_HZ / (divider * v.hz) - 1), divider === 32 ? 4 : 8, 2046);
    if (v.start || prevHi[s] < 0 || t >> 8 === prevHi[s]) return t;
    const edge = t >> 8 > prevHi[s] ? (prevHi[s] << 8) | 0xff : prevHi[s] << 8;
    return Math.abs(Math.log2((t + 1) / (edge + 1))) < 0.025 ? edge : t;
  };
  let waitPending = 0;
  const flushWait = () => {
    while (waitPending > 0) {
      const step = Math.min(125, waitPending);
      pushFrameCmds([0x80 + (step - 1)]);
      waitPending -= step;
    }
  };

  const emitApu = (cmds, reg, val) => {
    const v = val & 0xff;
    if (prevRegs[reg] === v) return;
    prevRegs[reg] = v;
    cmds.push(reg & 0x1f, v);
  };
  const emitMmc5 = (cmds, regOff, val) => {
    const v = val & 0xff;
    const key = 0x20 + regOff;
    if (prevRegs[key] === v) return;
    prevRegs[key] = v;
    cmds.push(key, v);
  };

  for (let f = 0; f < stream.frameCount; f++) {
    const cmds = [];

    // Pulses: 2A03 $4000-$4007, then MMC5 $5000-$5007 when the song needs more than three voices
    for (let s = 0; s < bassSlot; s++) {
      const mmc5 = s >= 2;
      const base = (s & 1) * 4;
      const emit = mmc5 ? emitMmc5 : emitApu;
      const v = voice(s, f);
      if (!v) {
        emit(cmds, base, 0x30);
        prevVol[s] = 0;
        continue;
      }
      const timer = timerFor(s, v, 16);
      const lv = clamp(steady(prevVol[s], (v.amp * toneGain(v.wave)) / 17, v.start), 1, 15);
      prevVol[s] = lv;
      emit(cmds, base, (waveToDuty(v.wave) << 6) | 0x30 | lv);
      if (!mmc5) emit(cmds, base + 1, 0x08); // disable sweep negate trap
      emit(cmds, base + 2, timer & 0xff);
      if (timer >> 8 !== prevHi[s]) {
        emit(cmds, base + 3, 0x08 | (timer >> 8));
        prevHi[s] = timer >> 8;
      }
    }

    // Triangle: on or off only, so quiet tails are cut. A note that follows straight on would be one unbroken tone,
    // so the triangle rests for a frame before it, which is how the next attack is heard
    const vb = voice(bassSlot, f);
    const nextStarts = (k) => f + k < stream.frameCount && voice(bassSlot, f + k)?.start;
    const triOff = !vb || vb.amp < Math.max(24, vb.note.peak * 0.3) || (!vb.start && nextStarts(1));
    if (triOff) {
      emitApu(cmds, 0x08, 0x80);
    } else {
      const timer = timerFor(4, vb, 32);
      emitApu(cmds, 0x08, 0xff);
      emitApu(cmds, 0x0a, timer & 0xff);
      const wasOff = prevVol[4] === 0;
      if (timer >> 8 !== prevHi[4] || wasOff) {
        cmds.push(0x0b, 0x08 | (timer >> 8));
        prevHi[4] = timer >> 8;
      }
    }
    prevVol[4] = triOff ? 0 : 1;

    // Noise, plus DPCM for recorded kicks and snares
    const sm = samples[f];
    const nz = noise[f];
    const sampled = sm && sm.wave !== FRAME_WAVE.NOISE_HAT && sm.amp >= 30;
    if (sampled && sm.start) {
      const snare = sm.wave === FRAME_WAVE.NOISE_SNARE;
      cmds.push(0x15, 0x0f, 0x10, 0x0d, 0x12, snare ? 0x05 : 0x00, 0x13, 0x10, 0x15, 0x1f);
      prevRegs[0x15] = 0x1f;
    }
    // Recorded snares and hats also need the noise voice: DPCM alone is too dull
    const smAmp = !sm ? 0 : sm.wave === FRAME_WAVE.NOISE_KICK ? sm.amp * 0.35 : sm.amp * 0.7;
    const dr = nz && nz.amp >= smAmp ? nz : sm ? { ...sm, amp: smAmp } : null;
    if (dr) {
      emitApu(cmds, 0x0c, 0x30 | clamp(Math.round(dr.amp / 17), 1, 15));
      emitApu(cmds, 0x0e, (dr.wave === FRAME_WAVE.NOISE_METAL ? 0x80 : 0) | nearestIndex(NES_NOISE_RATES, dr.rate));
      if (prevRegs[0x0f] < 0) emitApu(cmds, 0x0f, 0x08);
    } else {
      emitApu(cmds, 0x0c, 0x30);
    }

    if (cmds.length === 0) {
      waitPending++;
    } else {
      flushWait();
      // 0x80 ends this frame with 0 extra wait frames
      cmds.push(0x80);
      pushFrameCmds(cmds);
    }
  }
  flushWait();
  flushBank(0xff); // Loop back to bank 2

  // Bank 0: 6502 bankswitched delta-stream VM at $8000 (data banks swapped into $9000 via $5FF9)
  const asm = new Asm6502(0x8000);
  asm
    .label("init")
    .ldaImm(0x00)
    .staZp(0x12)
    .ldaImm(0x02)
    .staZp(0x13)
    .staAbs(0x5ff9)
    .ldaImm(0x00)
    .staZp(0x10)
    .ldaImm(0x90)
    .staZp(0x11)
    .ldaImm(0x0f)
    .staAbs(0x4015);
  if (useMmc5) {
    asm.ldaImm(0x03).staAbs(0x5015);
  }
  asm
    .rts()

    .label("play")
    .ldaZp(0x12)
    .beq("read_loop")
    .decZp(0x12)
    .rts()

    .label("next_byte")
    .ldyImm(0x00)
    .ldaIndY(0x10)
    .incZp(0x10)
    .bne("nb_done")
    .incZp(0x11)
    .label("nb_done")
    .rts()

    .label("read_loop")
    .jsr("next_byte")
    .cmpImm(0xff)
    .beq("do_loop")
    .cmpImm(0xfd)
    .beq("do_bank")
    .cmpImm(0x80)
    .bcs("do_wait")
    .cmpImm(0x20)
    .bcs("do_mmc5")
    .tax()
    .jsr("next_byte")
    .staAbsX(0x4000)
    .jmp("read_loop")

    .label("do_mmc5")
    .sec()
    .sbcImm(0x20)
    .tax()
    .jsr("next_byte")
    .staAbsX(0x5000)
    .jmp("read_loop")

    .label("do_wait")
    .sec()
    .sbcImm(0x80)
    .staZp(0x12)
    .rts()

    .label("do_bank")
    .incZp(0x13)
    .ldaZp(0x13)
    .staAbs(0x5ff9)
    .ldaImm(0x00)
    .staZp(0x10)
    .ldaImm(0x90)
    .staZp(0x11)
    .jmp("read_loop")

    .label("do_loop")
    .ldaImm(0x02)
    .staZp(0x13)
    .staAbs(0x5ff9)
    .ldaImm(0x00)
    .staZp(0x10)
    .ldaImm(0x90)
    .staZp(0x11)
    .rts();

  const { bytes: vmBytes, labels } = asm.assemble();
  const bank0 = new Uint8Array(4096);
  bank0.set(vmBytes);
  const bank1 = buildCompactDpcmBank();

  const header = new Uint8Array(128);
  header[0] = 0x4e; header[1] = 0x45; header[2] = 0x53; header[3] = 0x4d; header[4] = 0x1a;
  header[5] = 0x01; // version 1
  header[6] = 0x01; // 1 song
  header[7] = 0x01; // start song 1
  // load=$8000, init, play
  header[8] = 0x00; header[9] = 0x80;
  const initAddr = labels.get("init");
  const playAddr = labels.get("play");
  header[10] = initAddr & 0xff; header[11] = (initAddr >> 8) & 0xff;
  header[12] = playAddr & 0xff; header[13] = (playAddr >> 8) & 0xff;
  const title = String(stream.title || "ADAPTED NES").slice(0, 31);
  for (let i = 0; i < title.length; i++) header[0x0e + i] = title.charCodeAt(i) & 0x7f;
  const artist = "Chiptunes Live";
  for (let i = 0; i < artist.length; i++) header[0x2e + i] = artist.charCodeAt(i) & 0x7f;
  // NTSC speed = 16671 us -> 1000000/16671 = 59.9844 Hz (avoids nes_emu.c 16630..16670 clamp)
  header[0x6e] = 16671 & 0xff; header[0x6f] = (16671 >> 8) & 0xff;
  // 4 KB bank map: $8000=0(VM), $9000=2(stream), $C000=1(DPCM)
  header[0x70] = 0; header[0x71] = 2; header[0x72] = 0; header[0x73] = 0;
  header[0x74] = 1; header[0x75] = 0; header[0x76] = 0; header[0x77] = 0;
  header[0x78] = 0x1d; header[0x79] = 0x4e; // PAL speed default
  header[0x7a] = 0x00; // NTSC
  header[0x7b] = useMmc5 ? 0x08 : 0x00; // MMC5 only when > 3 tonal voices

  const romLen = (2 + banks.length) * 4096;
  const out = new Uint8Array(128 + romLen);
  out.set(header, 0);
  out.set(bank0, 128);
  out.set(bank1, 128 + 4096);
  for (let i = 0; i < banks.length; i++) {
    out.set(banks[i], 128 + (2 + i) * 4096);
  }
  return out;
}

// ============================================================
// Target 3: Sega Genesis YM2612 + SN76489 60 Hz .vgm
// ============================================================
const PSG_NOISE_RATES = [512, 1024, 2048].map((d) => PSG_NTSC_CLOCK_HZ / d);

// The SN76489 has only three noise colors, none of them bright. Squeezing a bright hiss into its lower range makes it
// stand out more, so turn it down in proportion.
function psgNoise(dr) {
  const color = nearestIndex(PSG_NOISE_RATES, dr.rate);
  return {
    mode: 0xe0 | (dr.wave === FRAME_WAVE.NOISE_METAL ? 0 : 4) | color,
    steps: ampToPsgSteps(dr.amp * Math.min(1, Math.pow(PSG_NOISE_RATES[color] / dr.rate, 0.35))),
  };
}

// SN76489 attenuator: 2 dB per step, 15 = full
function ampToPsgSteps(amp) {
  return 15 + 10 * Math.log10(Math.max(1, amp) / 255);
}

function ymFnumBlock(hz) {
  let block = 4;
  let fnum = Math.round((hz * (1 << (21 - block))) / 53267);
  while (fnum > 2047 && block < 7) { block++; fnum = Math.round((hz * (1 << (21 - block))) / 53267); }
  while (fnum < 512 && block > 0) { block--; fnum = Math.round((hz * (1 << (21 - block))) / 53267); }
  return { block: clamp(block, 0, 7), fnum: clamp(fnum, 1, 2047) };
}

// Flat-sustain FM patches: the level of the output operators then follows the song frame by frame. Each one was fitted
// by search on the real YM2612 core so that its overtones match the wave it stands in for, all equally loud.
const GEN_FRAME_PATCHES = {
  [FRAME_WAVE.PULSE_12]: { algo: 5, fb: 5, mul: [1, 1, 1, 8], tl: [26, 8, 69, 24], out: [1, 2, 3] },
  [FRAME_WAVE.PULSE_25]: { algo: 4, fb: 6, mul: [2, 1, 4, 2], tl: [30, 12, 31, 16], out: [1, 3] },
  [FRAME_WAVE.PULSE_50]: { algo: 6, fb: 6, mul: [2, 1, 1, 3], tl: [26, 15, 16, 19], out: [1, 2, 3] },
  [FRAME_WAVE.TRI_SUB]: { algo: 4, fb: 5, mul: [2, 1, 2, 1], tl: [15, 43, 53, 10], out: [1, 3] },
  [FRAME_WAVE.SAW_BRIGHT]: { algo: 5, fb: 6, mul: [1, 1, 1, 4], tl: [20, 25, 18, 14], out: [1, 2, 3] },
  [FRAME_WAVE.FM_WARM]: { algo: 7, fb: 5, mul: [1, 1, 5, 6], tl: [12, 19, 34, 35], out: [0, 1, 2, 3] },
};

const DAC_LEVELS = [1, 0.62, 0.38];

function buildGenesisDacSamples() {
  const rate = 8000;
  const len = 480;
  const bank = new Uint8Array(len * 3 * DAC_LEVELS.length);
  const kick = new Float32Array(len);
  const snare = new Float32Array(len);
  const hat = new Float32Array(len);
  let ph = 0;
  let lfsr = 0x5a3c;
  let prev = 0;
  for (let i = 0; i < len; i++) {
    const t = i / len;
    ph += (2 * Math.PI * (165 * Math.pow(0.22, t))) / rate;
    kick[i] = Math.sin(ph) * Math.pow(1 - t, 1.35);
    const bit = ((lfsr >> 0) ^ (lfsr >> 2) ^ (lfsr >> 3) ^ (lfsr >> 5)) & 1;
    lfsr = (lfsr >> 1) | (bit << 15);
    const noise = (lfsr & 1) ? 1 : -1;
    const body = Math.sin((2 * Math.PI * 195 * i) / rate) * Math.pow(1 - t, 3);
    snare[i] = (noise * 0.6 + body * 0.4) * Math.pow(1 - t, 1.6);
    hat[i] = (noise - prev) * 0.35 * Math.pow(1 - t, 4);
    prev = noise;
  }
  [kick, snare, hat].forEach((wave, k) => DAC_LEVELS.forEach((g, l) => {
    for (let i = 0; i < len; i++) bank[(k * DAC_LEVELS.length + l) * len + i] = clamp(Math.round(128 + wave[i] * g * 114), 0, 255);
  }));
  return { bank, len, rate };
}

function compileFrameStreamToGenesis(stream) {
  const cmds = [];
  const dac = buildGenesisDacSamples();
  const ym0 = (reg, val) => cmds.push(0x52, reg & 0xff, val & 0xff);
  const ym1 = (reg, val) => cmds.push(0x53, reg & 0xff, val & 0xff);
  const psg = (val) => cmds.push(0x50, val & 0xff);
  const opOffsets = [0x00, 0x08, 0x04, 0x0c];

  // VGM 1.60 Data Block (type 0x00 = YM2612 PCM) + DAC stream 0 setup
  const blen = dac.bank.length;
  cmds.push(0x67, 0x66, 0x00, blen & 0xff, (blen >> 8) & 0xff, (blen >> 16) & 0xff, (blen >> 24) & 0xff);
  for (let i = 0; i < blen; i++) cmds.push(dac.bank[i]);
  cmds.push(0x90, 0x00, 0x02, 0x00, 0x2a); // Stream 0 -> YM2612 port 0 reg $2A
  cmds.push(0x91, 0x00, 0x00, 0x01, 0x00); // Data bank 0, step=1, base=0
  cmds.push(0x92, 0x00, dac.rate & 0xff, (dac.rate >> 8) & 0xff, 0x00, 0x00);

  ym0(0x22, 0x00);
  ym0(0x27, 0x00);
  ym0(0x2b, 0x80); // Enable DAC on FM6
  psg(0x9f); psg(0xbf); psg(0xdf); psg(0xff);

  const loadPatch = (fmCh, waveKind) => {
    const p = GEN_FRAME_PATCHES[waveKind] || GEN_FRAME_PATCHES[FRAME_WAVE.FM_WARM];
    const port = fmCh < 3 ? ym0 : ym1;
    const ch = fmCh < 3 ? fmCh : fmCh - 3;
    port(0xb0 + ch, ((p.fb & 7) << 3) | (p.algo & 7));
    port(0xb4 + ch, 0xc0);
    for (let op = 0; op < 4; op++) {
      const o = ch + opOffsets[op];
      port(0x30 + o, p.mul[op]);
      port(0x40 + o, p.out.includes(op) ? 127 : p.tl[op]);
      port(0x50 + o, 31); // AR=31 (instant attack)
      port(0x60 + o, 0); // DR=0 (flat sustain for frame-exact TL control!)
      port(0x70 + o, 0); // SR=0
      port(0x80 + o, 0x0f); // SL=0, RR=15
      port(0x90 + o, 0x00);
    }
    return p;
  };

  const voice = assignVoices(stream, 8, -1);
  const noise = findDrums(stream, "noise");
  const samples = findDrums(stream, "sample");
  const fm = Array.from({ length: 5 }, () => ({ wave: -1, on: false, tl: -1, freq: -1 }));
  const psgLastDiv = [-1, -1, -1];
  const psgLastVol = [0, 0, 0, 0];
  let prevNoiseMode = -1;

  for (let f = 0; f < stream.frameCount; f++) {
    // FM1..FM5
    for (let i = 0; i < 5; i++) {
      const v = voice(i, f);
      const st = fm[i];
      const port = i < 3 ? ym0 : ym1;
      const ch = i < 3 ? i : i - 3;
      const keyCh = i < 3 ? i : i + 1;
      if (!v) {
        if (st.on) ym0(0x28, keyCh);
        st.on = false;
        continue;
      }
      // Change instrument only at the start of a note
      if (v.start && st.wave !== v.note.wave) {
        if (st.on) ym0(0x28, keyCh);
        st.on = false;
        loadPatch(i, v.note.wave);
        st.wave = v.note.wave;
        st.tl = -1;
      }
      const p = GEN_FRAME_PATCHES[st.wave];
      const { block, fnum } = ymFnumBlock(v.hz);
      const freq = (block << 11) | fnum;
      if (freq !== st.freq) {
        port(0xa4 + ch, freq >> 8);
        port(0xa0 + ch, freq & 0xff);
        st.freq = freq;
      }
      const tl = Math.max(0, steady(st.tl, -20 * Math.log10(v.amp / 255) / 0.75, v.start)); // 0.75 dB steps
      if (tl !== st.tl) for (const op of p.out) port(0x40 + ch + opOffsets[op], Math.min(127, p.tl[op] + tl - 3));
      st.tl = tl;
      if (v.start) {
        if (st.on) ym0(0x28, keyCh);
        ym0(0x28, 0xf0 | keyCh);
        st.on = true;
      }
    }

    // Voices 6-8 -> SN76489 PSG1..3
    for (let pIdx = 0; pIdx < 3; pIdx++) {
      const v = voice(5 + pIdx, f);
      if (!v) {
        if (psgLastVol[pIdx] > 0) psg(0x90 | (pIdx << 5) | 0x0f);
        psgLastVol[pIdx] = 0;
        continue;
      }
      let hz = v.hz;
      if (v.note.hz < 112) hz *= 2;
      const div = clamp(Math.round(PSG_NTSC_CLOCK_HZ / (32 * hz)), 1, 1023);
      if (div !== psgLastDiv[pIdx]) {
        psg(0x80 | (pIdx << 5) | (div & 0x0f));
        psg((div >> 4) & 0x3f);
        psgLastDiv[pIdx] = div;
      }
      const vol4 = clamp(steady(psgLastVol[pIdx], ampToPsgSteps(v.amp * toneGain(v.wave)), v.start), 1, 15);
      if (vol4 !== psgLastVol[pIdx]) psg(0x90 | (pIdx << 5) | (15 - vol4));
      psgLastVol[pIdx] = vol4;
    }

    // FM6 DAC one-shot samples (kick / snare)
    const startDac = (off, len) => {
      cmds.push(
        0x93, 0x00,
        off & 0xff, (off >> 8) & 0xff, (off >> 16) & 0xff, (off >> 24) & 0xff,
        0x01,
        len & 0xff, (len >> 8) & 0xff, (len >> 16) & 0xff, (len >> 24) & 0xff,
      );
    };
    const sm = samples[f];
    if (sm?.start) {
      const kind = sm.wave === FRAME_WAVE.NOISE_KICK ? 0 : sm.wave === FRAME_WAVE.NOISE_HAT ? 2 : 1;
      let peak = sm.amp;
      for (let k = 1; k < 3 && samples[f + k] && !samples[f + k].start; k++) peak = Math.max(peak, samples[f + k].amp);
      startDac((kind * DAC_LEVELS.length + nearestIndex(DAC_LEVELS, peak / 255)) * dac.len, dac.len);
    }

    // SN76489 noise
    const dr = noise[f];
    // The PSG noise is quiet next to the FM voices: loud drums get a recorded hit underneath
    if (dr?.start && !sm && dr.amp >= 110 && dr.wave !== FRAME_WAVE.NOISE_HAT) {
      const kind = dr.wave === FRAME_WAVE.NOISE_KICK ? 0 : 1;
      startDac((kind * DAC_LEVELS.length + nearestIndex(DAC_LEVELS, (dr.amp / 255) * 0.6)) * dac.len, dac.len);
    }
    if (dr) {
      const { mode, steps } = psgNoise(dr);
      if (mode !== prevNoiseMode) { psg(mode); prevNoiseMode = mode; }
      const vol4 = clamp(steady(psgLastVol[3], steps, dr.start), 1, 15);
      if (vol4 !== psgLastVol[3]) psg(0xf0 | (15 - vol4));
      psgLastVol[3] = vol4;
    } else {
      if (psgLastVol[3] > 0) psg(0xff);
      psgLastVol[3] = 0;
    }

    cmds.push(0x62); // Exact 60.000 Hz (735 samples @ 44100 Hz)
  }
  cmds.push(0x66);

  const headerLen = 0x40;
  const out = new Uint8Array(headerLen + cmds.length);
  out[0] = 0x56; out[1] = 0x67; out[2] = 0x6d; out[3] = 0x20;
  writeU32LE(out, 0x04, out.length - 4);
  writeU32LE(out, 0x08, 0x00000160);
  writeU32LE(out, 0x0c, PSG_NTSC_CLOCK_HZ);
  writeU32LE(out, 0x18, stream.frameCount * 735);
  writeU32LE(out, 0x24, 60);
  writeU32LE(out, 0x2c, GEN_YM_CLOCK_HZ);
  writeU32LE(out, 0x34, headerLen - 0x34);
  out.set(cmds, headerLen);
  return out;
}

// ============================================================
// Target 4: C64 SID NTSC 60 Hz PSID v2 .sid (MOS 6581)
// ============================================================
function waveToSidSpec(w) {
  switch (w) {
    case FRAME_WAVE.PULSE_12: return { ctrl: 0x40, pw: 0x0240, gain: 1.1 };
    case FRAME_WAVE.PULSE_25: return { ctrl: 0x40, pw: 0x0400, gain: 1 };
    case FRAME_WAVE.TRI_SUB: return { ctrl: 0x10, pw: 0x0800, gain: 1.5 };
    case FRAME_WAVE.SAW_BRIGHT: return { ctrl: 0x20, pw: 0x0800, gain: 1.5 };
    case FRAME_WAVE.FM_WARM: return { ctrl: 0x40, pw: 0x0600, gain: 1 };
    default: return { ctrl: 0x40, pw: 0x0800, gain: 1 };
  }
}

/**
 * Which SID voice plays a drum in each frame. The SID has no separate noise voice, so like C64 players do, a drum
 * borrows one for a few frames: an idle voice if there is one, else the least important.
 */
function placeSidDrums(stream, voice, drums) {
  const out = new Array(stream.frameCount * 3).fill(null);
  for (let f = 0; f < stream.frameCount; f++) {
    if (!drums[f]?.start) continue;
    let end = f + 1;
    while (end < stream.frameCount && end < f + 24 && drums[end] && !drums[end].start) end++;
    let best = 0;
    let bestCost = Infinity;
    let bestLen = 0;
    for (let s = 0; s < 3; s++) {
      let free = 0;
      while (f + free < end && !voice(s, f + free)) free++;
      const v = voice(s, f);
      // An idle voice plays the whole drum; a busy one gives up three frames
      const len = free >= 3 ? free : Math.min(3, end - f);
      const cost = free >= 3 ? -free : v ? v.note.rank * (v.start ? 1.6 : 1) : 40;
      if (cost < bestCost) { best = s; bestCost = cost; bestLen = len; }
    }
    if (bestCost > 0 && drums[f].amp < bestCost * 0.35) continue; // too quiet to interrupt a note for
    for (let k = f; k < f + bestLen; k++) out[k * 3 + best] = drums[k];
  }
  // Kicks: a falling triangle
  const thumpOn = placeThumps(stream, voice, [0, 1, 2], drums.thump, (s, k) => Boolean(out[k * 3 + s]));
  for (let f = 0; f < stream.frameCount; f++) {
    if (thumpOn[f] >= 0) out[f * 3 + thumpOn[f]] = { ...drums.thump[f], tone: drums.thump[f].hz };
  }
  return out;
}

const SID_FPS = 1022730 / (263 * 65); // NTSC C64 video frame rate, same as in web/emu-worker.js

function compileFrameStreamToSid(source) {
  const stream = retime(source, SID_FPS);
  const voice = assignVoices(stream, 3, -1);
  const drums = placeSidDrums(stream, voice, findDrums(stream, "all", true));
  // The whole song must fit in C64 memory: long, busy songs get slightly coarser vibrato and fades until it does
  let sid = null;
  for (const [cents, slack] of [[3, 0.7], [8, 0.7], [16, 1.2], [25, 1.8], [40, 3]]) {
    sid = buildSid(stream, voice, drums, cents, slack);
    if (sid.complete) break;
  }
  return sid.bytes;
}

// From this sustain level up (of 15) the attack is not worth hiding
const SID_LOUD_LEVEL = 10;
// How far ahead a swelling note is followed to find its loudest level
const SID_SWELL_FRAMES = 12;

function buildSid(stream, voice, drums, cents, slack) {
  let complete = true; // false when the song did not fit in memory
  const MAX_DATA_BYTES = 0xcfe0 - 0x0900;
  const streamBytes = [];
  const prevRegs = new Int16Array(0x19).fill(-1);
  const regDirty = (cmds, r, v) => {
    const val = v & 0xff;
    if (prevRegs[r] === val) return;
    prevRegs[r] = val;
    cmds.push(r, val);
  };

  let waitPending = 0;
  const flushWait = () => {
    while (waitPending > 0) {
      const cnt = Math.min(255, waitPending);
      streamBytes.push(0xfc, cnt);
      waitPending -= cnt;
    }
  };

  const freqNow = [0, 0, 0];
  const minStep = Math.pow(2, cents / 1200) - 1;

  // No filter: a voice routed into it while no filter output is switched on is simply silent, which is how the
  // start of each note is hidden (below). That needs the 8580: on a 6581 muting a voice moves the output level,
  // which pops. Master volume 15.
  const initRegs = [
    0x15, 0x00, 0x16, 0xb8, 0x17, 0x10, 0x18, 0x0f,
    0x05, 0x00, 0x06, 0x00, 0x0c, 0x00, 0x0d, 0x00, 0x13, 0x00, 0x14, 0x00,
  ];
  for (let i = 0; i < initRegs.length; i += 2) prevRegs[initRegs[i]] = initRegs[i + 1];

  // What each voice should be doing on each frame
  const want = (s, f) => {
    if (f >= stream.frameCount) return null;
    const dr = drums[f * 3 + s];
    const v = voice(s, f);
    if (!v && !dr) return null;
    const spec = dr ? (dr.tone ? { ctrl: 0x10, pw: 0 } : { ctrl: 0x80, pw: 0 }) : waveToSidSpec(v.wave);
    const freq = dr?.tone
      ? clamp(Math.round(dr.tone * SID_NTSC_FREQ_SCALE), 1, 65535)
      : dr
        ? clamp(Math.round((dr.rate * 1048576) / SID_NTSC_CLOCK_HZ), 256, 65535)
        : clamp(Math.round(v.hz * SID_NTSC_FREQ_SCALE), 1, 65535);
    let exact = (dr ? dr.amp * (dr.tone ? 1.5 : 1) : v.amp * spec.gain) / 17;
    // Leave the envelope high enough for the note that continues after a drum
    if (dr && v) exact = Math.max(exact, (v.amp * waveToSidSpec(v.wave).gain) / 17);
    return { spec, freq, exact, start: dr ? dr.start : v.start };
  };

  // Attack, decay and release stay at 0 and the sustain level follows the song frame by frame. That tracks any
  // falling level exactly; a rise needs a new attack, because the SID envelope cannot climb on its own. An attack
  // always shoots to full level before it settles: on a quiet note that is a loud click. So the attack is played
  // one frame early with the voice muted, and the note itself starts on time, already at its level. A note that
  // swells goes straight to its loudest level, since every further rise would cost another muted frame.
  const plan = new Array(stream.frameCount * 3).fill(null);
  for (let s = 0; s < 3; s++) {
    let level = 0; // sustain level while sounding, 0 = gate off
    let holdUntil = -1;
    for (let f = 0; f < stream.frameCount; f++) {
      const w = want(s, f);
      if (!w) { level = 0; holdUntil = -1; continue; }
      if (w.start) holdUntil = -1;
      let lv = f <= holdUntil ? level : clamp(steady(level, w.exact, w.start, slack), 1, 15);
      const attack = !level || (w.start && lv >= level) || lv >= level + 3;
      if (attack) {
        let peak = w.exact;
        holdUntil = f;
        for (let g = f + 1; g < f + SID_SWELL_FRAMES; g++) {
          const n = want(s, g);
          if (!n || n.start) break;
          if (n.exact > peak * 1.12) { peak = n.exact; holdUntil = g; }
        }
        if (holdUntil > f) lv = clamp(Math.round(peak), 1, 15);
      }
      // A loud note barely overshoots, so it keeps its attack and loses no frame
      const fall = !attack && lv < level;
      plan[f * 3 + s] = { ...w, lv, attack, hide: attack && lv < SID_LOUD_LEVEL, fall };
      // A small rise is not followed: the level stays where the envelope really is
      if (attack || fall) level = lv;
    }
  }

  const sounding = [false, false, false];
  for (let f = 0; f < stream.frameCount; f++) {
    if (streamBytes.length > MAX_DATA_BYTES - 64) { complete = false; break; }
    const cmds = [];
    // The voices whose attack is hidden during this frame
    let muted = 0;
    for (let s = 0; s < 3; s++) {
      const now = plan[f * 3 + s];
      const next = f + 1 < stream.frameCount ? plan[(f + 1) * 3 + s] : null;
      if (next?.hide || (f === 0 && now?.hide)) muted |= 1 << s;
    }
    regDirty(cmds, 0x17, 0x10 | muted);
    for (let s = 0; s < 3; s++) {
      const base = s * 7;
      const hidden = Boolean(muted & (1 << s));
      // On the very first frame there was no earlier one to hide the attack in: the note itself is a frame late
      const w = hidden ? (f === 0 && plan[s]?.hide ? plan[s] : plan[(f + 1) * 3 + s]) : plan[f * 3 + s];
      if (!w) {
        if (sounding[s]) regDirty(cmds, base + 4, prevRegs[base + 4] & 0xfe);
        sounding[s] = false;
        continue;
      }
      if (hidden || w.start || w.attack || Math.abs(w.freq - freqNow[s]) > freqNow[s] * minStep) {
        regDirty(cmds, base, w.freq & 0xff);
        regDirty(cmds, base + 1, w.freq >> 8);
        freqNow[s] = w.freq;
      }
      if (w.spec.ctrl === 0x40) {
        regDirty(cmds, base + 2, w.spec.pw & 0xff);
        regDirty(cmds, base + 3, w.spec.pw >> 8);
      }
      if (hidden || (w.attack && !w.hide)) {
        if (sounding[s]) cmds.push(base + 4, w.spec.ctrl);
        regDirty(cmds, base + 6, w.lv << 4);
        cmds.push(base + 4, w.spec.ctrl | 1);
        prevRegs[base + 4] = w.spec.ctrl | 1;
        sounding[s] = true;
      } else {
        if (w.fall) regDirty(cmds, base + 6, w.lv << 4);
        regDirty(cmds, base + 4, w.spec.ctrl | 1);
      }
    }

    if (f === 0) {
      // Always terminate frame 0 with 0xfd so init's single jsr("play") runs ONLY frame 0 at t=0ms
      // and leaves ($FB/$FC) pointing cleanly at frame 1 for libsidplayfp's play #1 at ~15ms.
      for (let i = 0; i < cmds.length; i++) streamBytes.push(cmds[i]);
      streamBytes.push(0xfd);
    } else if (cmds.length === 0) {
      waitPending++;
    } else {
      flushWait();
      for (let i = 0; i < cmds.length; i++) streamBytes.push(cmds[i]);
      streamBytes.push(0xfd); // end-of-frame yield
    }
  }
  flushWait();
  streamBytes.push(0xfe); // loop to start

  // 6502 delta-stream VM at $0800 (zero-page: $FB/$FC=ptr, $FD=wait)
  // Execute frame 0 immediately in init (t=0ms); libsidplayfp calls play #1 at ~15.15ms (frame 1) at exact 60.00 Hz.
  const asm2 = new Asm6502(0x0800);
  asm2.label("init");
  // Set every register (gates last). web/emu-worker.js patchAdaptedSidStart() rewrites these immediates, the wait
  // count and the stream pointer to start mid-song without emulating everything before it: keep this layout in sync.
  const initVals = new Uint8Array(0x19);
  for (let i = 0; i < initRegs.length; i += 2) initVals[initRegs[i]] = initRegs[i + 1];
  const gateRegs = [0x04, 0x0b, 0x12];
  for (const r of [...initVals.keys()].filter((k) => !gateRegs.includes(k)).concat(gateRegs)) {
    asm2.ldaImm(initVals[r]).staAbs(0xd400 + r);
  }
  asm2
    .ldaImm(0x00)
    .staZp(0xfd)
    .emit(0xa9).lo("stream_data").staZp(0xfb)
    .emit(0xa9).hi("stream_data").staZp(0xfc)
    .jsr("play")
    .rts()

    .label("play")
    .ldaZp(0xfd)
    .beq("read_loop")
    .decZp(0xfd)
    .rts()

    .label("next_b")
    .ldyImm(0x00)
    .ldaIndY(0xfb)
    .incZp(0xfb)
    .bne("nb_ok")
    .incZp(0xfc)
    .label("nb_ok")
    .rts()

    .label("read_loop")
    .jsr("next_b")
    .cmpImm(0xfd)
    .beq("done")
    .cmpImm(0xfc)
    .beq("do_wait")
    .cmpImm(0xfe)
    .beq("do_loop")
    .tax()
    .jsr("next_b")
    .staAbsX(0xd400)
    .jmp("read_loop")

    .label("do_wait")
    .jsr("next_b")
    .staZp(0xfd)
    .decZp(0xfd)
    .rts()

    .label("do_loop")
    .emit(0xa9).lo("stream_data").staZp(0xfb)
    .emit(0xa9).hi("stream_data").staZp(0xfc)
    .rts()

    .label("done")
    .rts()

    .label("stream_data")
    .data(streamBytes);

  const { bytes: vmAndData, labels } = asm2.assemble();
  const initAddr = labels.get("init");
  const playAddr = labels.get("play");

  const header = new Uint8Array(124);
  const putStr = (off, s, max) => { for (let i = 0; i < Math.min(s.length, max); i++) header[off + i] = s.charCodeAt(i) & 0x7f; };
  const putU16BE = (off, v) => { header[off] = (v >> 8) & 0xff; header[off + 1] = v & 0xff; };
  putStr(0x00, "PSID", 4);
  putU16BE(0x04, 2);
  putU16BE(0x06, 0x007c);
  putU16BE(0x08, 0x0800);
  putU16BE(0x0a, initAddr);
  putU16BE(0x0c, playAddr);
  putU16BE(0x0e, 1);
  putU16BE(0x10, 1);
  putStr(0x16, String(stream.title || "ADAPTED SID"), 31);
  putStr(0x36, "Chiptunes Live", 31);
  putStr(0x56, "2026 Chiptunes", 31);
  putU16BE(0x76, 0x0028); // NTSC 60 Hz + MOS 8580

  const sid = new Uint8Array(124 + vmAndData.length);
  sid.set(header, 0);
  sid.set(vmAndData, 124);
  return { bytes: sid, complete };
}

// ============================================================
// Target 5: Sega Master System SN76489 PSG 60 Hz .vgm
// (Pure PSG so all 3 tonal voices, including GB Wave leads, and drums render cleanly
//  on vgm_emu.wasm without routing voices into silent YM2413 OPLL.)
// ============================================================

const PSG_FLOOR_HZ = 112; // the SN76489 stops at 109 Hz

/** How far a note is lifted (x1, x2, x4...) when the notes of its line below `below` Hz go up by `up`. */
function psgLift(hz, { up, below }) {
  let lift = hz < below ? up : 1;
  while (hz * lift < PSG_FLOOR_HZ) lift *= 2;
  return lift;
}

/**
 * A bass line that goes below the SN76489's range is played an octave or two up as a whole, so that its notes keep
 * their distance from each other. Each source voice gets the lift that breaks the fewest of its steps, and raises the
 * fewest notes that had no need of it.
 */
function psgOctaves(stream) {
  const lines = Array.from({ length: MAX_VOICES }, () => []);
  for (const n of findNotes(stream)) lines[n.v].push(n.hz);
  return lines.map((line) => {
    let best = { up: 1, below: 0 };
    let bestCost = Infinity;
    for (const [up, below] of [[1, 0], [2, 160], [2, 250], [2, 500], [4, 160], [4, 250], [4, 500]]) {
      const option = { up, below };
      let cost = 0;
      let prev = 0;
      for (const hz of line) {
        const lift = psgLift(hz, option);
        if (prev && lift !== prev) cost++;
        if (lift > psgLift(hz, { up: 1, below: 0 })) cost += 0.3;
        prev = lift;
      }
      if (cost < bestCost) {
        best = option;
        bestCost = cost;
      }
    }
    return best;
  });
}

function compileFrameStreamToSms(stream) {
  const cmds = [];
  const psg = (val) => cmds.push(0x50, val & 0xff);

  psg(0x9f); psg(0xbf); psg(0xdf); psg(0xff);

  const psgDiv = [-1, -1, -1];
  const psgVol = [0, 0, 0, 0];
  let prevNoiseMode = -1;
  const voice = assignVoices(stream, 3, -1);
  const drums = findDrums(stream, "all", true);
  const thumpOn = placeThumps(stream, voice, [0, 1, 2], drums.thump);
  const octave = psgOctaves(stream);

  for (let f = 0; f < stream.frameCount; f++) {
    const th = drums.thump[f];
    const tones = [0, 1, 2].map((s) => {
      const v = th && s === thumpOn[f]
        ? { hz: Math.max(PSG_FLOOR_HZ, th.hz * 2), amp: th.amp * 0.8, wave: FRAME_WAVE.PULSE_50, start: th.start, note: { up: 1 } }
        : voice(s, f);
      if (!v) return null;
      const up = (v.note.up ||= psgLift(v.note.hz, octave[v.note.v]));
      const div = clamp(Math.round(PSG_NTSC_CLOCK_HZ / (32 * v.hz * up)), 1, 1023);
      return { div, amp: v.amp * toneGain(v.wave), start: v.start };
    });
    // Two squares on one pitch add up or cancel by chance: the louder one plays for both
    for (const [a, b] of [[0, 1], [0, 2], [1, 2]]) {
      if (!tones[a] || !tones[b] || tones[a].div !== tones[b].div) continue;
      const [keep, drop] = tones[a].amp >= tones[b].amp ? [a, b] : [b, a];
      tones[keep].amp = Math.min(255, Math.hypot(tones[a].amp, tones[b].amp));
      tones[drop] = null;
    }
    for (let s = 0; s < 3; s++) {
      const v = tones[s];
      if (!v) {
        if (psgVol[s] > 0) psg(0x90 | (s << 5) | 0x0f);
        psgVol[s] = 0;
        continue;
      }
      if (v.div !== psgDiv[s]) {
        psg(0x80 | (s << 5) | (v.div & 0x0f));
        psg((v.div >> 4) & 0x3f);
        psgDiv[s] = v.div;
      }
      const vol4 = clamp(steady(psgVol[s], ampToPsgSteps(v.amp) - 2, v.start), 1, 15);
      if (vol4 !== psgVol[s]) psg(0x90 | (s << 5) | (15 - vol4));
      psgVol[s] = vol4;
    }

    const dr = drums[f];
    if (dr) {
      const { mode, steps } = psgNoise(dr);
      if (mode !== prevNoiseMode) { psg(mode); prevNoiseMode = mode; }
      const vol4 = clamp(steady(psgVol[3], steps - 2, dr.start), 1, 15);
      if (vol4 !== psgVol[3]) psg(0xf0 | (15 - vol4));
      psgVol[3] = vol4;
    } else {
      if (psgVol[3] > 0) psg(0xff);
      psgVol[3] = 0;
    }

    cmds.push(0x62); // Exact 60.000 Hz
  }
  cmds.push(0x66);

  const headerLen = 0x40;
  const out = new Uint8Array(headerLen + cmds.length);
  out[0] = 0x56; out[1] = 0x67; out[2] = 0x6d; out[3] = 0x20;
  writeU32LE(out, 0x04, out.length - 4);
  writeU32LE(out, 0x08, 0x00000150);
  writeU32LE(out, 0x0c, PSG_NTSC_CLOCK_HZ);
  writeU32LE(out, 0x10, 0); // Pure SN76489 PSG (no YM2413 OPLL clock)
  writeU32LE(out, 0x18, stream.frameCount * 735);
  writeU32LE(out, 0x24, 60);
  writeU32LE(out, 0x34, headerLen - 0x34);
  out.set(cmds, headerLen);
  return out;
}

/**
 * Compile a canonical 60 Hz FrameStream into the exact native binary for any target console.
 */
export function compileFrameStreamToTarget(stream, targetSys) {
  switch (targetSys) {
    case "gb": return compileFrameStreamToGb(stream);
    case "nes": return compileFrameStreamToNes(stream);
    case "gen": return compileFrameStreamToGenesis(stream);
    case "sid": return compileFrameStreamToSid(stream);
    case "sms": return compileFrameStreamToSms(stream);
    default: return compileFrameStreamToNes(stream);
  }
}
