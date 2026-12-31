#!/usr/bin/env node
// Adapt the starter song between every pair of consoles and compile the result.
import assert from "node:assert/strict";
import {
  CONSOLE_TRACKER_SPECS, createNativeSong, adaptChipSong, compileNativeSong,
} from "../src/chips/native-tracker-hub.js";

const systems = ["gb", "nes", "gen", "sid", "sms"];
let pairs = 0;
for (const from of systems) {
  for (const to of systems) {
    if (from === to) continue;
    const source = createNativeSong(from);
    const before = JSON.stringify(source);
    const song = adaptChipSong(source, to);
    assert.equal(song.sys, to, `${from} -> ${to}: wrong console`);
    assert.equal(song.bpm, source.bpm, `${from} -> ${to}: tempo changed`);
    assert.equal(JSON.stringify(source), before, `${from} -> ${to}: source song was modified`);
    const notes = song.phrases.flatMap((p) => p?.steps ?? []).filter((s) => s?.note > 0 || s?.midi > 0).length;
    assert.ok(notes > 0, `${from} -> ${to}: no notes`);
    const { primary } = compileNativeSong(song);
    assert.ok(primary.length > 1024 && new Set(primary).size > 16, `${from} -> ${to}: empty export`);
    pairs++;
  }
}
assert.deepEqual(systems.map((s) => CONSOLE_TRACKER_SPECS[s].channels.length), [4, 5, 10, 3, 4]);
console.log(`[adapt] ${pairs} console pairs adapted and compiled`);
