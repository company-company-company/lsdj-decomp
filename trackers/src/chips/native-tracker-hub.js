// Unified Native Console Tracker Hub (src/chips/native-tracker-hub.js)
// Ties together LSDj-NES (5-ch), LSDj-MD (10-ch), LSDj-SID (3-ch + 6581 Filter), and LSDj-SMS (PSG + CH3-Link + .sms ROM)
// with bidirectional role-based adaptation and native hardware compilation.

import {
  CONSOLE_TRACKER_SPECS,
  extractMusicalRoles,
  decodeGbstToTimeline,
  decodeEmuFramesToTimeline,
  compileRolesToGbst,
  midiToName,
} from "./tracker-core.js";
import {
  FRAME_WAVE,
  extractFrameStreamFromGbst,
  extractFrameStreamFromChipSong,
  extractFrameStreamFromEmu,
  compileFrameStreamToTarget,
} from "./frame-adapt.js";
import { createDefaultGbSong, arrangeRolesToGbSong, compileGbChipSong } from "./lsdj-gb.js";
import { createDefaultNesSong, arrangeRolesToNesSong, compileNesChipSong } from "./lsdj-nes.js";
import { createDefaultGenesisSong, arrangeRolesToGenesisSong, compileGenesisChipSong } from "./lsdj-genesis.js";
import { createDefaultSidSong, arrangeRolesToSidSong, compileSidChipSong } from "./lsdj-sid.js";
import { createDefaultSmsSong, arrangeRolesToSmsSong, compileSmsChipSong } from "./lsdj-sms.js";

export {
  CONSOLE_TRACKER_SPECS,
  extractMusicalRoles,
  decodeGbstToTimeline,
  decodeEmuFramesToTimeline,
  compileRolesToGbst,
  midiToName,
  FRAME_WAVE,
  extractFrameStreamFromGbst,
  extractFrameStreamFromChipSong,
  extractFrameStreamFromEmu,
  compileFrameStreamToTarget,
};

export function createNativeSong(sys) {
  switch (sys) {
    case "gb": return createDefaultGbSong();
    case "nes": return createDefaultNesSong();
    case "gen": return createDefaultGenesisSong();
    case "sid": return createDefaultSidSong();
    case "sms": return createDefaultSmsSong();
    default: return createDefaultNesSong();
  }
}

/**
 * Bidirectional, non-destructive role-based adaptation between ANY two consoles
 * (e.g. GB -> NES, NES -> Genesis, Genesis -> C64 SID, C64 SID -> SMS, SMS -> GB).
 */
export function adaptChipSong(sourceSong, targetSys) {
  const roles = extractMusicalRoles(sourceSong);
  switch (targetSys) {
    case "gb": return arrangeRolesToGbSong(roles);
    case "nes": return arrangeRolesToNesSong(roles);
    case "gen": return arrangeRolesToGenesisSong(roles);
    case "sid": return arrangeRolesToSidSong(roles);
    case "sms": return arrangeRolesToSmsSong(roles);
    default: return arrangeRolesToNesSong(roles);
  }
}

/**
 * Compile any native ChipSong to its real hardware binaries.
 */
export function compileNativeSong(chipSong) {
  switch (chipSong.sys) {
    case "gb": {
      const res = compileGbChipSong(chipSong);
      return { sys: "gb", primary: res.rom, ext: "gb", secondary: res.pocket, secondaryExt: "pocket", emuBytes: res.gbst, label: "Game Boy Cartridge (.gb)" };
    }
    case "nes": {
      const res = compileNesChipSong(chipSong);
      return { sys: "nes", primary: res.rom, ext: "nes", secondary: res.nsf, secondaryExt: "nsf", emuBytes: res.nsf, apuStream: res.apuStream, label: "NES Cartridge (.nes)" };
    }
    case "gen": {
      const res = compileGenesisChipSong(chipSong);
      return { sys: "gen", primary: res.rom, ext: "md", secondary: res.vgm, secondaryExt: "vgm", emuBytes: res.vgm, label: "Genesis Cartridge (.md)" };
    }
    case "sid": {
      const res = compileSidChipSong(chipSong);
      return { sys: "sid", primary: res.sid, ext: "sid", secondary: res.prg, secondaryExt: "prg", emuBytes: res.sid, label: "C64 PSID v2 (.sid)" };
    }
    case "sms": {
      const res = compileSmsChipSong(chipSong);
      return { sys: "sms", primary: res.rom, ext: "sms", secondary: res.vgm, secondaryExt: "vgm", emuBytes: res.vgm, label: "Master System ROM (.sms)" };
    }
    default:
      throw new Error(`Unsupported native tracker system: ${chipSong.sys}`);
  }
}
