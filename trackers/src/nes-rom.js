// Pure JS ES module (browser + Node) for building real playable NES (.nes)
// multi-song jukebox cartridges (iNES Mapper 2 / UNROM, up to 512 KiB PRG-ROM + 8 KiB CHR-RAM).
//
// The embedded 6502 jukebox kernel is assembled from src/nes-jukebox.s via ca65/ld65
// using scripts/build-nes-jukebox.sh.

const NES_KERNEL_CODE_B64 = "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";
const NES_KERNEL_VECS_B64 = "x8AgwD3B";

const PRG_BANK_SIZE = 16384;
const MAX_SWITCH_BANKS = 31; // 31 switchable + 1 fixed = 32 banks = 512 KiB max UNROM
const MAX_TRACKS = 32;

// Fixed metadata offsets inside the final 16 KiB PRG bank ($C000-$FFFF -> offset 0x0000..0x3FFF)
const META_BASE       = 0x2000; // $E000
const META_COUNT      = META_BASE + 0x000;
const META_MAXBANK    = META_BASE + 0x001;
const META_PLTITLE    = META_BASE + 0x002; // 28 bytes
const META_START_BANK = META_BASE + 0x020; // 32 bytes
const META_START_LO   = META_BASE + 0x040; // 32 bytes
const META_START_HI   = META_BASE + 0x060; // 32 bytes
const META_LOOP_BANK  = META_BASE + 0x080; // 32 bytes
const META_LOOP_LO    = META_BASE + 0x0A0; // 32 bytes
const META_LOOP_HI    = META_BASE + 0x0C0; // 32 bytes
const META_TITLES     = META_BASE + 0x100; // 32 * 32 bytes
const META_ARTISTS    = META_BASE + 0x500; // 32 * 32 bytes

function decodeBase64(b64) {
  if (typeof Buffer !== "undefined") {
    return new Uint8Array(Buffer.from(b64, "base64"));
  }
  const bin = atob(b64);
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
  return out;
}

function sanitizeNesAscii(str, len) {
  const clean = String(str || "")
    .toUpperCase()
    .replace(/[\u2013\u2014]/g, "-")
    .replace(/[^A-Z0-9 !"#$%&'()*+,\-./:;<=>?@[\\\]^_]/g, " ")
    .replace(/\s+/g, " ")
    .trim();
  const out = new Uint8Array(len);
  out.fill(0x20);
  for (let i = 0; i < Math.min(clean.length, len); i++) {
    const code = clean.charCodeAt(i);
    out[i] = code >= 0x20 && code <= 0x5F ? code : 0x20;
  }
  return out;
}

function emitWaitFrames(out, count) {
  let rem = count;
  while (rem > 0) {
    const chunk = Math.min(127, rem);
    out.push(0x7F + chunk); // 0x80 = wait 1 frame ... 0xFE = wait 127 frames
    rem -= chunk;
  }
}

/**
 * Compacts per-frame 2A03 APU snapshots ({ regs: Uint8Array(24) }) or write logs
 * ({ writes: Array<[reg, val]> }) into the bankable NES jukebox stream format.
 *
 * Stream opcodes:
 *   0x00..0x15, val : write val to $4000 + reg
 *   0x80..0xFE      : end of frame, wait (cmd - 0x7F) frames (1..127)
 *   0xFF            : end of track
 *
 * @param {Array<{ regs?: Uint8Array|number[], writes?: Array<[number, number]>, retrigger?: number } | Uint8Array>} frames
 * @returns {Uint8Array}
 */
export function encodeNesApuFrames(frames, opts = {}) {
  if (!Array.isArray(frames) || frames.length === 0) {
    return new Uint8Array([0x80, 0xFF]);
  }

  const allowDmc = Boolean(opts && opts.allowDmc);
  const statusMask = allowDmc ? 0x1F : 0x0F;
  const out = [];
  const prev = new Int16Array(24).fill(-1);
  let pendingWaits = 0;

  for (let f = 0; f < frames.length; f++) {
    const entry = frames[f];
    const frameWrites = [];

    if (entry && Array.isArray(entry.writes)) {
      for (let i = 0; i < entry.writes.length; i++) {
        const pair = entry.writes[i];
        let reg = pair[0];
        if (reg >= 0x4000) reg -= 0x4000;
        const val = pair[1] & 0xFF;
        const isDmcReg = allowDmc && reg >= 0x10 && reg <= 0x13;
        if ((reg >= 0x00 && reg <= 0x0F) || isDmcReg || reg === 0x15) {
          const masked = reg === 0x15 ? (val & statusMask) : val;
          frameWrites.push([reg, masked]);
          prev[reg] = masked;
        }
      }
    } else {
      const regs = entry instanceof Uint8Array || Array.isArray(entry)
        ? entry
        : (entry && entry.regs);
      const retrig = (entry && entry.retrigger) ? entry.retrigger : 0;

      if (regs && regs.length >= 16) {
        // Check status register ($4015) first so channels are enabled before triggers
        if (regs.length > 0x15) {
          const st = regs[0x15] & statusMask;
          if (st !== prev[0x15]) {
            frameWrites.push([0x15, st]);
            prev[0x15] = st;
          }
        } else if (f === 0) {
          frameWrites.push([0x15, 0x0F]);
          prev[0x15] = 0x0F;
        }

        // Standard 4 tonal/noise channels ($4000-$400F)
        for (let r = 0; r < 16; r++) {
          const val = regs[r] & 0xFF;
          const forceTrig =
            (r === 0x03 && (retrig & 1)) ||
            (r === 0x07 && (retrig & 2)) ||
            (r === 0x0B && (retrig & 4)) ||
            (r === 0x0F && (retrig & 8));
          if (forceTrig || val !== prev[r]) {
            frameWrites.push([r, val]);
            prev[r] = val;
          }
        }

        // Optional 5th-channel DMC writes ($4010-$4013: rate, direct DAC $4011, sample addr/len)
        if (allowDmc && regs.length >= 0x14) {
          for (let r = 0x10; r <= 0x13; r++) {
            const val = regs[r] & 0xFF;
            if (val !== prev[r] && (prev[r] !== -1 || val !== 0)) {
              frameWrites.push([r, val]);
              prev[r] = val;
            }
          }
        }
      }
    }

    if (frameWrites.length > 0) {
      if (pendingWaits > 0) {
        emitWaitFrames(out, pendingWaits);
        pendingWaits = 0;
      }
      for (let i = 0; i < frameWrites.length; i++) {
        out.push(frameWrites[i][0], frameWrites[i][1]);
      }
    }
    pendingWaits++;
  }

  if (pendingWaits > 0) {
    emitWaitFrames(out, pendingWaits);
  }
  out.push(0xFF);
  return new Uint8Array(out);
}

/**
 * Traces an NSF or NSFe binary through recomp/build/nes_emu.wasm at 60 Hz and
 * encodes the resulting RP2A03 register timeline into a bankable NES APU stream.
 *
 * Works in both browser (pass opts.wasmBytes or fetches opts.wasmUrl || "/nes_emu.wasm")
 * and Node (pass opts.wasmBytes or auto-reads recomp/build/nes_emu.wasm).
 *
 * @param {Uint8Array|ArrayBuffer} nsfBytes
 * @param {number} [songIndex=0]
 * @param {number} [durationSec=60]
 * @param {{ wasmBytes?: Uint8Array|ArrayBuffer, wasmUrl?: string }} [opts]
 * @returns {Promise<Uint8Array>}
 */
export async function traceNsfToApuStream(nsfBytes, songIndex = 0, durationSec = 60, opts = {}) {
  const raw = nsfBytes instanceof Uint8Array ? nsfBytes : new Uint8Array(nsfBytes);
  let wasmBuf = opts.wasmBytes;

  if (!wasmBuf) {
    if (typeof process !== "undefined" && process.versions && process.versions.node) {
      const fsMod = await import(/* webpackIgnore: true */ "node:fs/promises");
      const pathMod = await import(/* webpackIgnore: true */ "node:path");
      const urlMod = await import(/* webpackIgnore: true */ "node:url");
      const here = pathMod.dirname(urlMod.fileURLToPath(import.meta.url));
      const wasmPath = pathMod.resolve(here, "../recomp/build/nes_emu.wasm");
      wasmBuf = await fsMod.readFile(wasmPath);
    } else if (typeof fetch === "function") {
      const resp = await fetch(opts.wasmUrl || "/nes_emu.wasm");
      if (!resp.ok) {
        throw new Error(`traceNsfToApuStream: failed to fetch nes_emu.wasm (HTTP ${resp.status})`);
      }
      wasmBuf = await resp.arrayBuffer();
    } else {
      throw new Error("traceNsfToApuStream: provide opts.wasmBytes in this environment");
    }
  }

  const { instance } = await WebAssembly.instantiate(wasmBuf, {});
  const ex = instance.exports;
  const memBuf = ex.memory.buffer;
  const inPtr = ex.emu_get_input_ptr();
  const inCap = ex.emu_get_input_cap();
  const outPtr = ex.emu_get_output_ptr();
  const telPtr = ex.emu_get_telemetry_ptr();

  if (raw.length > inCap) {
    throw new Error(`traceNsfToApuStream: NSF size ${raw.length} exceeds ${inCap} bytes`);
  }

  // Run at 12 kHz for fast 60 Hz frame stepping (emu_init requires > 8000 Hz)
  const sr = 12000;
  ex.emu_init(sr);
  new Uint8Array(memBuf, inPtr, raw.length).set(raw);
  const rc = ex.emu_load(inPtr, raw.length, songIndex | 0);
  if (rc < 0) {
    throw new Error(`traceNsfToApuStream: emu_load failed (${rc})`);
  }

  // Telemetry chip_regs[0..23] lives at byte offset 2128 in EmuTelemetry (recomp/emu_abi.h)
  const chipRegs = new Uint32Array(memBuf, telPtr + 2128, 24);
  const totalFrames = Math.max(1, Math.round(durationSec * 60));
  const samplesPerFrame = sr / 60.098814;
  let sampAcc = 0;
  const frames = [];

  for (let f = 0; f < totalFrames; f++) {
    sampAcc += samplesPerFrame;
    const step = Math.floor(sampAcc);
    sampAcc -= step;
    ex.emu_render(outPtr, step);
    const snap = new Uint8Array(24);
    for (let r = 0; r < 24; r++) snap[r] = chipRegs[r] & 0xFF;
    frames.push({ regs: snap });
  }

  return encodeNesApuFrames(frames);
}

/**
 * Builds a complete, hardware-playable iNES Mapper 2 (UNROM) multi-song NES ROM (.nes).
 *
 * @param {{
 *   title?: string,
 *   tracks: Array<{
 *     title?: string,
 *     artist?: string,
 *     apuStream?: Uint8Array,
 *     frames?: Array<any>,
 *     loopOffset?: number,
 *     durationSec?: number
 *   }>
 * }} opts
 * @returns {Uint8Array}
 */
export function buildNesJukeboxRom({ title = "CHIPTUNES NES MIX", tracks = [] } = {}) {
  if (!NES_KERNEL_CODE_B64 || !NES_KERNEL_VECS_B64) {
    throw new Error("buildNesJukeboxRom: 6502 kernel not embedded (run scripts/build-nes-jukebox.sh)");
  }
  if (!Array.isArray(tracks) || tracks.length === 0) {
    throw new Error("buildNesJukeboxRom: tracks must be a non-empty array");
  }

  const kernelCode = decodeBase64(NES_KERNEL_CODE_B64);
  const kernelVecs = decodeBase64(NES_KERNEL_VECS_B64);
  if (kernelCode.length > META_BASE) {
    throw new Error(`buildNesJukeboxRom: 6502 kernel (${kernelCode.length} B) overlaps metadata`);
  }

  const list = tracks.slice(0, MAX_TRACKS);
  const maxStreamBytes = MAX_SWITCH_BANKS * PRG_BANK_SIZE;

  // Pack all track streams contiguously into switchable banks 0..30
  const packedChunks = [];
  const metaTracks = [];
  let cursor = 0;

  for (let i = 0; i < list.length; i++) {
    const tr = list[i];
    let stream = tr.apuStream instanceof Uint8Array
      ? tr.apuStream
      : (tr.apuStream ? new Uint8Array(tr.apuStream) : encodeNesApuFrames(tr.frames || []));

    if (stream.length === 0 || stream[stream.length - 1] !== 0xFF) {
      const terminated = new Uint8Array(stream.length + 1);
      terminated.set(stream);
      terminated[stream.length] = 0xFF;
      stream = terminated;
    }

    if (cursor + stream.length > maxStreamBytes) {
      if (metaTracks.length === 0) {
        // Truncate single oversized track cleanly to fit 496 KiB
        const fit = maxStreamBytes - 1;
        const cut = new Uint8Array(fit + 1);
        cut.set(stream.subarray(0, fit));
        cut[fit] = 0xFF;
        stream = cut;
      } else {
        break; // Fit as many full tracks as 512 KiB UNROM allows
      }
    }

    const startOffset = cursor;
    const startBank = Math.floor(startOffset / PRG_BANK_SIZE);
    const startAddr = 0x8000 + (startOffset % PRG_BANK_SIZE);

    let loopBank = 0xFF;
    let loopAddr = 0x8000;
    if (typeof tr.loopOffset === "number" && tr.loopOffset >= 0 && tr.loopOffset < stream.length) {
      const absLoop = startOffset + tr.loopOffset;
      loopBank = Math.floor(absLoop / PRG_BANK_SIZE);
      loopAddr = 0x8000 + (absLoop % PRG_BANK_SIZE);
    }

    packedChunks.push({ offset: startOffset, bytes: stream });
    metaTracks.push({
      title: tr.title || `TRACK ${String(i + 1).padStart(2, "0")}`,
      artist: tr.artist || "CHIPTUNES.APP",
      startBank,
      startAddr,
      loopBank,
      loopAddr,
    });
    cursor += stream.length;
  }

  const usedSwitchBanks = Math.max(1, Math.ceil(cursor / PRG_BANK_SIZE));
  const minTotalBanks = usedSwitchBanks + 1; // +1 for fixed last bank ($C000-$FFFF)
  let prgBanks = 4; // minimum 64 KiB (4 x 16 KiB)
  while (prgBanks < minTotalBanks && prgBanks < 32) prgBanks *= 2;
  if (prgBanks < minTotalBanks) {
    throw new Error("buildNesJukeboxRom: stream data exceeds 512 KiB UNROM limit");
  }

  const rom = new Uint8Array(16 + prgBanks * PRG_BANK_SIZE);

  // iNES 1.0 Header (Mapper 2 UNROM, Vertical Mirroring, 8 KiB CHR-RAM)
  rom[0] = 0x4E; // 'N'
  rom[1] = 0x45; // 'E'
  rom[2] = 0x53; // 'S'
  rom[3] = 0x1A;
  rom[4] = prgBanks; // 16 KiB PRG-ROM bank count
  rom[5] = 0;        // 0 CHR-ROM banks => 8 KiB CHR-RAM
  rom[6] = 0x21;     // Mapper 2 low nibble (0x20) | Vertical mirroring (0x01)
  rom[7] = 0x00;     // Mapper 2 high nibble (0x00)

  // Fill PRG with 0xFF (authentic EPROM erased state)
  rom.fill(0xFF, 16);

  // Copy packed track streams into switchable banks 0..usedSwitchBanks-1
  for (const chunk of packedChunks) {
    rom.set(chunk.bytes, 16 + chunk.offset);
  }

  // Populate fixed last bank ($C000-$FFFF)
  const fixedBase = 16 + (prgBanks - 1) * PRG_BANK_SIZE;
  rom.set(kernelCode, fixedBase);
  rom.set(kernelVecs, fixedBase + 0x3FFA);

  // Patch playlist metadata table at $E000 (fixedBase + 0x2000)
  rom[fixedBase + META_COUNT] = metaTracks.length;
  rom[fixedBase + META_MAXBANK] = prgBanks - 2;
  rom.set(sanitizeNesAscii(title, 28), fixedBase + META_PLTITLE);

  for (let i = 0; i < MAX_TRACKS; i++) {
    if (i < metaTracks.length) {
      const mt = metaTracks[i];
      rom[fixedBase + META_START_BANK + i] = mt.startBank & 0x1F;
      rom[fixedBase + META_START_LO + i] = mt.startAddr & 0xFF;
      rom[fixedBase + META_START_HI + i] = (mt.startAddr >>> 8) & 0xFF;
      rom[fixedBase + META_LOOP_BANK + i] = mt.loopBank & 0xFF;
      rom[fixedBase + META_LOOP_LO + i] = mt.loopAddr & 0xFF;
      rom[fixedBase + META_LOOP_HI + i] = (mt.loopAddr >>> 8) & 0xFF;
      rom.set(sanitizeNesAscii(mt.title, 32), fixedBase + META_TITLES + i * 32);
      rom.set(sanitizeNesAscii(mt.artist, 32), fixedBase + META_ARTISTS + i * 32);
    } else {
      rom[fixedBase + META_START_BANK + i] = 0;
      rom[fixedBase + META_START_LO + i] = 0x00;
      rom[fixedBase + META_START_HI + i] = 0x80;
      rom[fixedBase + META_LOOP_BANK + i] = 0xFF;
      rom[fixedBase + META_LOOP_LO + i] = 0x00;
      rom[fixedBase + META_LOOP_HI + i] = 0x80;
      rom.fill(0x20, fixedBase + META_TITLES + i * 32, fixedBase + META_TITLES + (i + 1) * 32);
      rom.fill(0x20, fixedBase + META_ARTISTS + i * 32, fixedBase + META_ARTISTS + (i + 1) * 32);
    }
  }

  return rom;
}
