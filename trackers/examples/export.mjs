#!/usr/bin/env node
// Take one song, adapt it to all five consoles, and write a file for each.
import fs from "node:fs";
import path from "node:path";
import { createNativeSong, adaptChipSong, compileNativeSong } from "../src/chips/native-tracker-hub.js";

const outDir = path.resolve(process.argv[2] || "out");
fs.mkdirSync(outDir, { recursive: true });

const source = createNativeSong("gb");
for (const sys of ["gb", "nes", "gen", "sid", "sms"]) {
  const song = sys === "gb" ? source : adaptChipSong(source, sys);
  const { primary, ext, secondary, secondaryExt } = compileNativeSong(song);
  for (const [bytes, type] of [[primary, ext], [secondary, secondaryExt]]) {
    if (!bytes || !type) continue;
    const file = path.join(outDir, `song-${sys}.${type}`);
    fs.writeFileSync(file, bytes);
    console.log(`${file}  ${bytes.length} bytes`);
  }
}
