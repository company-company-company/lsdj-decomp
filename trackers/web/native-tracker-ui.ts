// Native Multi-Console LSDj Tracker UI (web/native-tracker-ui.ts)
// Authentic LSDj screen map (Song -> Chain -> Phrase -> Instrument -> Table -> Groove -> Hardware Screen)
// adapted natively to Game Boy (4-ch), NES (5-ch + DPCM), Sega Genesis (10-ch), C64 SID (3-ch + 6581 Filter), and Master System (PSG + OPLL).

import {
  CONSOLE_TRACKER_SPECS,
  createNativeSong,
  adaptChipSong,
  compileNativeSong,
  decodeGbstToTimeline,
  midiToName,
} from "../src/chips/native-tracker-hub.js";
import {
  makeEmptyChain,
  makeEmptyPhrase,
  ensureTablesAndGrooves,
  OPLL_PATCH_NAMES,
} from "../src/chips/tracker-core.js";
import { GB_WAVE_PRESETS } from "../src/chips/lsdj-gb.js";
import { GENESIS_FM_PRESETS } from "../src/chips/lsdj-genesis.js";

export type NativeTrackerSys = "gb" | "nes" | "gen" | "sid" | "sms";
type ScreenId = "song" | "chain" | "phrase" | "instr" | "table" | "groove" | "hw";

const ALL_SYS: readonly NativeTrackerSys[] = ["gb", "nes", "gen", "sid", "sms"];
const SCREEN_ORDER: readonly ScreenId[] = ["song", "chain", "phrase", "instr", "table", "groove", "hw"];

// 2-octave QWERTY piano map (semitone offset from current octave C)
const QWERTY_PIANO: Record<string, number> = {
  z: 0, s: 1, x: 2, d: 3, c: 4, v: 5, g: 6, b: 7, h: 8, n: 9, j: 10, m: 11,
  q: 12, "2": 13, w: 14, "3": 15, e: 16, r: 17, "5": 18, t: 19, "6": 20, y: 21, "7": 22, u: 23,
};

// eslint-disable-next-line @typescript-eslint/no-explicit-any
type AnyChipSong = any;

export interface NativeTrackerCallbacks {
  onDownload: (bytes: Uint8Array, title: string, ext: string) => void;
  onPlayHardware: (sys: NativeTrackerSys, emuBytes: Uint8Array, title: string, bpm: number) => Promise<void>;
  onStopHardware: () => void;
  onChannelMuteMask?: (sys: NativeTrackerSys, mask: number) => void;
  onPreviewNote?: (sys: NativeTrackerSys, midi: number) => void;
  importCurrentPlayingTimeline?: () => Promise<AnyChipSong | null>;
  getCurrentGbLsdjBytes?: () => Uint8Array | null;
  getCurrentGbstBytes?: () => Uint8Array | null;
  getCurrentTitle?: () => string;
  getCurrentBpm?: () => number;
}

const FM_ALGO_DIAGRAMS = [
  "0: [1]->[2]->[3]->(4)",
  "1: [1+2]->[3]->(4)",
  "2: [1]+([2]->[3])->(4)",
  "3: ([1]->[2])+[3]->(4)",
  "4: ([1]->(2)) + ([3]->(4))",
  "5: [1]->((2)+(3)+(4))",
  "6: ([1]->(2))+(3)+(4)",
  "7: (1)+(2)+(3)+(4) [4-Carriers]",
];

export class NativeTrackerStudio {
  private root: HTMLElement;
  private cb: NativeTrackerCallbacks;
  private sys: NativeTrackerSys = "gb";
  private screen: ScreenId = "song";
  private songs: Record<NativeTrackerSys, AnyChipSong>;
  private selCh = 0;
  private selChain = 0;
  private selPhrase = 0;
  private selStep = 0;
  private selIns = 0;
  private selTable = 0;
  private selGroove = 0;
  private muteMask = 0x3ff;
  private clipPhrase: Array<{ note: number; ins: number; fxCmd: string; fxVal: number }> | null = null;
  private clipChain: Array<{ phrase: number; transpose: number }> | null = null;
  private static readonly STORAGE_KEY = "chiptunes-native-tracker-v2";
  private pianoOctave = 4;
  private liveRow = -1;
  private recompileTimer = 0;
  private statusText = "Ready -- press Play on Emulator to run on real cycle-accurate WASM hardware.";
  private isPlayingLive = false;
  private keyHandler: (e: KeyboardEvent) => void;

  constructor(root: HTMLElement, cb: NativeTrackerCallbacks) {
    this.root = root;
    this.cb = cb;
    this.songs = {
      gb: ensureTablesAndGrooves(createNativeSong("gb")),
      nes: ensureTablesAndGrooves(createNativeSong("nes")),
      gen: ensureTablesAndGrooves(createNativeSong("gen")),
      sid: ensureTablesAndGrooves(createNativeSong("sid")),
      sms: ensureTablesAndGrooves(createNativeSong("sms")),
    };
    this.loadSavedSongs();
    this.keyHandler = (e: KeyboardEvent) => this.onKeyDown(e);
    document.addEventListener("keydown", this.keyHandler);
    this.render();
  }

  private loadSavedSongs() {
    try {
      const raw = localStorage.getItem(NativeTrackerStudio.STORAGE_KEY);
      if (!raw) return;
      const parsed = JSON.parse(raw);
      if (!parsed || typeof parsed !== "object") return;
      for (const id of ALL_SYS) {
        const candidate = parsed[id];
        if (candidate && typeof candidate === "object" && Array.isArray(candidate.songRows) && Array.isArray(candidate.phrases)) {
          candidate.sys = id;
          this.songs[id] = ensureTablesAndGrooves(candidate);
        }
      }
    } catch {
      // Ignore corrupt localStorage entries and keep fresh starter songs
    }
  }

  private persistSongs() {
    try {
      localStorage.setItem(NativeTrackerStudio.STORAGE_KEY, JSON.stringify(this.songs));
    } catch {
      // Ignore quota or privacy-mode storage failures
    }
  }

  private scheduleLiveRecompile() {
    if (this.recompileTimer) clearTimeout(this.recompileTimer);
    if (!this.isPlayingLive) return;
    this.recompileTimer = window.setTimeout(() => {
      this.recompileTimer = 0;
      if (!this.isPlayingLive) return;
      void (async () => {
        try {
          const activeSys = this.sys;
          const song = this.songs[activeSys];
          const out = compileNativeSong(song);
          if (!this.isPlayingLive || this.sys !== activeSys) return;
          await this.cb.onPlayHardware(activeSys, out.emuBytes, song.title, song.bpm);
          this.cb.onChannelMuteMask?.(activeSys, this.muteMask);
          this.statusText = `Live-updated ${CONSOLE_TRACKER_SPECS[activeSys].name} (${song.bpm} BPM)`;
          const stEl = this.root.querySelector<HTMLElement>(".nt-status");
          if (stEl) stEl.textContent = this.statusText;
        } catch (err) {
          this.statusText = `Live recompile failed: ${(err as Error).message}`;
          const stEl = this.root.querySelector<HTMLElement>(".nt-status");
          if (stEl) stEl.textContent = this.statusText;
        }
      })();
    }, 260);
  }

  private onSongMutated() {
    this.persistSongs();
    this.scheduleLiveRecompile();
  }

  public updateLivePlayhead(row: number) {
    this.liveRow = row & 0xff;
    this.root.querySelectorAll(".nt-playing-row").forEach((el) => el.classList.remove("nt-playing-row"));
    if (!this.isPlayingLive) return;
    if (this.screen === "phrase") {
      const btn = this.root.querySelector(`[data-nt-sel-step="${this.liveRow & 15}"]`);
      btn?.closest("tr")?.classList.add("nt-playing-row");
    } else if (this.screen === "song") {
      const len = Math.max(1, this.songs[this.sys]?.songRows?.length || 1);
      const btn = this.root.querySelector(`[data-nt-song-row="${this.liveRow % len}"]`);
      btn?.closest("tr")?.classList.add("nt-playing-row");
    } else if (this.screen === "chain") {
      const btn = this.root.querySelector(`[data-nt-chain-slot="${this.liveRow & 15}"]`);
      btn?.closest("tr")?.classList.add("nt-playing-row");
    }
  }

  public get isLive(): boolean {
    return this.isPlayingLive;
  }

  public open(initialSys?: NativeTrackerSys, screen?: ScreenId) {
    if (screen) this.screen = screen;
    if (initialSys && ALL_SYS.includes(initialSys)) {
      this.sys = initialSys;
      this.selCh = 0;
      this.selChain = 0;
      this.selPhrase = 0;
      this.selStep = 0;
      this.selIns = 0;
      this.muteMask = 0x3ff;
    }
    this.render();
  }

  public stopLive() {
    if (this.recompileTimer) {
      clearTimeout(this.recompileTimer);
      this.recompileTimer = 0;
    }
    this.liveRow = -1;
    if (this.isPlayingLive) {
      this.isPlayingLive = false;
      this.cb.onStopHardware();
      this.statusText = "Stopped.";
      this.render();
    }
  }

  private onKeyDown(e: KeyboardEvent) {
    const modal = this.root.closest<HTMLElement>("#native-tracker-modal");
    if (!modal || modal.hidden) return;
    if (e.metaKey || e.ctrlKey) return;

    const active = document.activeElement as HTMLElement | null;
    const tag = active?.tagName;
    if (tag === "INPUT" || tag === "TEXTAREA" || tag === "SELECT") return;

    // Alt+ArrowLeft / Alt+ArrowRight cycles LSDj screens cleanly from any view
    if (e.altKey && (e.key === "ArrowLeft" || e.key === "ArrowRight")) {
      e.preventDefault();
      const idx = SCREEN_ORDER.indexOf(this.screen);
      const next = (idx + (e.key === "ArrowRight" ? 1 : -1) + SCREEN_ORDER.length) % SCREEN_ORDER.length;
      this.screen = SCREEN_ORDER[next];
      this.render();
      return;
    }

    const low = e.key.toLowerCase();
    const screenMap: Record<string, ScreenId> = {
      s: "song",
      c: "chain",
      p: "phrase",
      i: "instr",
      t: "table",
      g: "groove",
      h: "hw",
    };

    // On Phrase screen, allow QWERTY piano note entry (use Alt+S/C/P/I/T/G/H or Alt+Arrows to switch screens)
    if (this.screen === "phrase" && !e.altKey) {
      if (e.key === "ArrowUp" || e.key === "ArrowDown") {
        e.preventDefault();
        this.selStep = (this.selStep + (e.key === "ArrowDown" ? 1 : -1) + 16) & 15;
        this.render();
        return;
      }
      if (e.key === "[" || e.key === "]") {
        e.preventDefault();
        this.pianoOctave = Math.max(2, Math.min(6, this.pianoOctave + (e.key === "]" ? 1 : -1)));
        this.statusText = `Piano octave: ${this.pianoOctave}`;
        this.render();
        return;
      }
      if (e.key === "Backspace" || e.key === "Delete") {
        const phr = this.songs[this.sys].phrases?.[this.selPhrase];
        if (phr?.steps?.[this.selStep]) {
          e.preventDefault();
          phr.steps[this.selStep].note = 0;
          this.onSongMutated();
          this.statusText = `Cleared step ${this.selStep.toString(16).toUpperCase().padStart(2, "0")}`;
          this.render();
        }
        return;
      }
      if (Object.prototype.hasOwnProperty.call(QWERTY_PIANO, low)) {
        const phr = this.songs[this.sys].phrases?.[this.selPhrase];
        if (phr?.steps?.[this.selStep]) {
          e.preventDefault();
          const midi = Math.max(24, Math.min(96, (this.pianoOctave + 1) * 12 + QWERTY_PIANO[low]));
          phr.steps[this.selStep].note = midi;
          phr.steps[this.selStep].ins = this.selIns;
          this.onSongMutated();
          this.cb.onPreviewNote?.(this.sys, midi);
          this.statusText = `Wrote ${midiToName(midi)} at step ${this.selStep.toString(16).toUpperCase().padStart(2, "0")}`;
          this.selStep = (this.selStep + 1) & 15;
          this.render();
        }
        return;
      }
    }

    if (screenMap[low]) {
      e.preventDefault();
      this.screen = screenMap[low];
      this.render();
    }
  }

  private async togglePlayLive() {
    if (this.isPlayingLive) {
      this.stopLive();
      return;
    }
    try {
      const song = this.songs[this.sys];
      const out = compileNativeSong(song);
      const emuLabel =
        this.sys === "gb"
          ? "DMG-01 Hardware APU (GBST)"
          : this.sys === "nes"
          ? "nes_emu.wasm (2A03 + DPCM)"
          : this.sys === "gen"
          ? "vgm_emu.wasm (YM2612 + PSG)"
          : this.sys === "sid"
          ? "sid_emu.wasm (reSIDfp 6581/8580)"
          : "vgm_emu.wasm (SN76489 + OPLL)";
      this.isPlayingLive = true;
      this.statusText = `Playing live on ${emuLabel} (${song.bpm} BPM)...`;
      this.render();
      await this.cb.onPlayHardware(this.sys, out.emuBytes, song.title, song.bpm);
      this.cb.onChannelMuteMask?.(this.sys, this.muteMask);
    } catch (err) {
      this.isPlayingLive = false;
      this.statusText = `Emulator play failed: ${(err as Error).message}`;
      this.render();
    }
  }

  public getSong(): AnyChipSong {
    return this.songs[this.sys];
  }

  private switchSys(next: NativeTrackerSys) {
    if (this.isPlayingLive) this.stopLive();
    this.sys = next;
    this.selCh = 0;
    this.selChain = 0;
    this.selPhrase = 0;
    this.selStep = 0;
    this.selIns = 0;
    this.muteMask = 0x3ff;
    this.statusText = `Switched to ${CONSOLE_TRACKER_SPECS[next].name} (${CONSOLE_TRACKER_SPECS[next].chip})`;
    this.render();
  }

  private adaptFromCurrentTo(target: NativeTrackerSys) {
    if (this.isPlayingLive) this.stopLive();
    const src = this.songs[this.sys];
    this.songs[target] = adaptChipSong(src, target);
    this.sys = target;
    this.selCh = 0;
    this.selChain = 0;
    this.selPhrase = 0;
    this.selStep = 0;
    this.selIns = 0;
    this.onSongMutated();
    this.statusText = `Adapted "${src.title}" -> ${CONSOLE_TRACKER_SPECS[target].name} (${CONSOLE_TRACKER_SPECS[target].channels.length} native channels)`;
    this.render();
  }

  private exportHardware(secondary = false) {
    try {
      const song = this.songs[this.sys];
      const out = compileNativeSong(song);
      if (secondary && out.secondary && out.secondaryExt) {
        this.cb.onDownload(out.secondary, song.title, out.secondaryExt);
        this.statusText = `Exported ${(out.secondary.length / 1024).toFixed(1)} KiB .${out.secondaryExt} (${CONSOLE_TRACKER_SPECS[this.sys].name})`;
      } else {
        this.cb.onDownload(out.primary, song.title, out.ext);
        this.statusText = `Exported ${(out.primary.length / 1024).toFixed(1)} KiB ${out.label}`;
      }
      this.render();
    } catch (err) {
      this.statusText = `Export failed: ${(err as Error).message}`;
      this.render();
    }
  }

  private createNewPhrase(song: AnyChipSong, cloneFromId = -1): number {
    song.phrases = song.phrases || [];
    const nextId = song.phrases.length;
    const phr = makeEmptyPhrase(nextId);
    if (cloneFromId >= 0 && song.phrases[cloneFromId]) {
      phr.steps = song.phrases[cloneFromId].steps.map((s: { note: number; ins: number; fxCmd: string; fxVal: number }) => ({ ...s }));
    }
    song.phrases.push(phr);
    return nextId;
  }

  private createNewChain(song: AnyChipSong): number {
    song.chains = song.chains || [];
    const nextId = song.chains.length;
    const ch = makeEmptyChain(nextId);
    const pid = this.createNewPhrase(song);
    ch.entries[0] = { phrase: pid, transpose: 0 };
    song.chains.push(ch);
    return nextId;
  }

  private captureFocusSelector(): string | null {
    const active = document.activeElement as HTMLElement | null;
    if (!active || !this.root.contains(active)) return null;
    if (active.id) return `#${active.id}`;
    const attrs = [
      "data-nt-sys",
      "data-nt-scr",
      "data-nt-adapt",
      "data-nt-play",
      "data-nt-export",
      "data-nt-sel-ins",
      "data-nt-ins-field",
      "data-nt-ins-bool",
      "data-nt-hw-bool",
      "data-nt-hw-str",
      "data-nt-hw-num",
      "data-nt-groove",
      "data-nt-sel-step",
    ];
    for (const attr of attrs) {
      const val = active.getAttribute(attr);
      if (val !== null) return `[${attr}="${val}"]`;
    }
    if (active.hasAttribute("data-nt-note-step")) {
      return `[data-nt-note-step="${active.getAttribute("data-nt-note-step")}"][data-nt-note-delta="${active.getAttribute("data-nt-note-delta")}"]`;
    }
    if (active.hasAttribute("data-nt-tsp-idx")) {
      return `[data-nt-tsp-idx="${active.getAttribute("data-nt-tsp-idx")}"][data-nt-tsp-delta="${active.getAttribute("data-nt-tsp-delta")}"]`;
    }
    return null;
  }

  private render() {
    const focusSel = this.captureFocusSelector();
    const spec = CONSOLE_TRACKER_SPECS[this.sys];
    const song = this.songs[this.sys];

    this.root.style.setProperty("--nt-accent", spec.accent);

    const sysTabs = ALL_SYS
      .map((id) => {
        const s = CONSOLE_TRACKER_SPECS[id];
        return `<button type="button" class="nt-sys-tab${id === this.sys ? " active" : ""}" data-nt-sys="${id}">${s.name}</button>`;
      })
      .join("");

    const screens: Array<{ id: ScreenId; key: string; label: string }> = [
      { id: "song", key: "S", label: "Song" },
      { id: "chain", key: "C", label: "Chain" },
      { id: "phrase", key: "P", label: "Phrase" },
      { id: "instr", key: "I", label: "Instr" },
      { id: "table", key: "T", label: "Table" },
      { id: "groove", key: "G", label: "Groove" },
      { id: "hw", key: "H", label: spec.hwScreenName },
    ];

    const screenTabs = screens
      .map(
        (sc) =>
          `<button type="button" class="nt-scr-tab${sc.id === this.screen ? " active" : ""}" data-nt-scr="${sc.id}"><kbd>${sc.key}</kbd> ${sc.label}</button>`,
      )
      .join("");

    const adaptBtns = ALL_SYS
      .filter((id) => id !== this.sys)
      .map((id) => `<button type="button" class="nt-mini-btn" data-nt-adapt="${id}">Adapt -> ${id.toUpperCase()}</button>`)
      .join("");

    let bodyHtml = "";
    if (this.screen === "song") bodyHtml = this.renderSongScreen(song, spec);
    else if (this.screen === "chain") bodyHtml = this.renderChainScreen(song);
    else if (this.screen === "phrase") bodyHtml = this.renderPhraseScreen(song, spec);
    else if (this.screen === "instr") bodyHtml = this.renderInstrScreen(song, spec);
    else if (this.screen === "table") bodyHtml = this.renderTableScreen(song);
    else if (this.screen === "groove") bodyHtml = this.renderGrooveScreen(song);
    else bodyHtml = this.renderHwScreen(song, spec);

    const altExtLabel =
      this.sys === "gb"
        ? ".POCKET"
        : this.sys === "nes"
        ? ".NSF"
        : this.sys === "sid"
        ? ".PRG"
        : this.sys === "gen" || this.sys === "sms"
        ? ".VGM"
        : "";
    const primaryExt =
      this.sys === "gb"
        ? ".gb"
        : this.sys === "nes"
        ? ".nes"
        : this.sys === "gen"
        ? ".md"
        : this.sys === "sid"
        ? ".sid"
        : ".sms";

    // On phones these rows scroll sideways; a redraw must not jump them back to the start
    const rows = [".nt-sys-bar", ".nt-screen-nav", ".nt-actions"];
    const scrolled = rows.map((sel) => this.root.querySelector(sel)?.scrollLeft ?? 0);

    this.root.innerHTML = `
      <div class="nt-shell">
        <div class="nt-header">
          <div class="nt-sys-bar">${sysTabs}</div>
          <div class="nt-meta-bar">
            <input type="text" class="nt-title-input" id="nt-title-input" value="${this.esc(song.title)}" maxlength="24" aria-label="Song title" />
            <label class="nt-bpm-wrap">BPM <input type="number" id="nt-bpm-input" min="70" max="200" value="${song.bpm}" /></label>
            <span class="nt-chip-badge">${spec.chip}</span>
          </div>
        </div>
        <div class="nt-screen-nav">${screenTabs}</div>
        <div class="nt-body">${bodyHtml}</div>
        <div class="nt-footer">
          <div class="nt-actions">
            <button type="button" class="nt-primary-btn" data-nt-play="1">${this.isPlayingLive ? "Stop Emulator" : "Play on Emulator"}</button>
            <button type="button" class="nt-mini-btn" data-nt-export="primary">Export ${primaryExt.toUpperCase()}</button>
            ${altExtLabel ? `<button type="button" class="nt-mini-btn" data-nt-export="secondary">Export ${altExtLabel}</button>` : ""}
            <button type="button" class="nt-mini-btn" data-nt-import-playing="1">Import Playing</button>
            <button type="button" class="nt-mini-btn" data-nt-save-json="1">Save .JSON</button>
            <button type="button" class="nt-mini-btn" data-nt-load-json="1">Load .JSON</button>
            <button type="button" class="nt-mini-btn" data-nt-reset-song="1">Reset Song</button>
            <input type="file" id="nt-load-json-input" accept=".json,application/json" hidden />
            <span class="nt-sep">|</span>
            ${adaptBtns}
          </div>
          <div class="nt-status">${this.esc(this.statusText)}</div>
          <div class="nt-fx-help">${this.esc(spec.fxHelp)} · Alt+Arrows switch screens</div>
        </div>
      </div>
    `;

    rows.forEach((sel, i) => {
      const row = this.root.querySelector(sel);
      if (!row || row.scrollWidth <= row.clientWidth) return;
      row.scrollLeft = scrolled[i];
      const tab = row.querySelector(".active")?.getBoundingClientRect();
      if (!tab) return;
      const box = row.getBoundingClientRect();
      if (tab.right > box.right) row.scrollLeft += tab.right - box.right;
      else if (tab.left < box.left) row.scrollLeft -= box.left - tab.left;
    });

    this.bindEvents();
    if (this.isPlayingLive && this.liveRow >= 0) {
      this.updateLivePlayhead(this.liveRow);
    }
    if (focusSel) {
      const target = this.root.querySelector<HTMLElement>(focusSel);
      target?.focus();
    }
  }

  private isEmptyChain(song: AnyChipSong, cid: number): boolean {
    return !Number.isFinite(cid) || cid < 0 || (cid === 0xff && !song.chains?.[0xff]);
  }

  private isEmptyPhrase(song: AnyChipSong, pid: number): boolean {
    return !Number.isFinite(pid) || pid < 0 || (pid === 0xff && !song.phrases?.[0xff]);
  }

  private renderSongScreen(song: AnyChipSong, spec: (typeof CONSOLE_TRACKER_SPECS)["nes"]) {
    const head = `<tr><th>ROW</th>${spec.channels.map((c, ch) => {
      const on = ((this.muteMask >> ch) & 1) === 1;
      return `<th><button type="button" class="nt-cell${on ? " sel" : ""}" data-nt-mute-ch="${ch}" title="Toggle mute ${c.label}">${c.label}</button></th>`;
    }).join("")}</tr>`;
    const rows = (song.songRows || [])
      .slice(0, 32)
      .map((row: number[], rIdx: number) => {
        const cells = spec.channels
          .map((_, ch) => {
            const cid = row[ch] ?? -1;
            const empty = this.isEmptyChain(song, cid);
            const txt = empty ? "--" : cid.toString(16).toUpperCase().padStart(2, "0");
            const active = ch === this.selCh && cid === this.selChain && !empty;
            return `<td><button type="button" class="nt-cell${active ? " sel" : ""}" data-nt-song-row="${rIdx}" data-nt-song-ch="${ch}" data-nt-song-cid="${empty ? -1 : cid}" aria-label="Row ${rIdx} ${spec.channels[ch]?.label || "CH"} chain ${txt}">${txt}</button></td>`;
          })
          .join("");
        return `<tr><td class="nt-idx">${rIdx.toString(16).toUpperCase().padStart(2, "0")}</td>${cells}</tr>`;
      })
      .join("");
    return `<div class="nt-subbar">Song Grid (click channel header to Mute, chain to edit, -- to create)
      <button type="button" class="nt-mini-btn" data-nt-add-row="1">+ Row</button>
      <button type="button" class="nt-mini-btn" data-nt-del-row="1">- Last Row</button>
    </div>
    <div class="nt-grid-wrap"><table class="nt-grid"><thead>${head}</thead><tbody>${rows}</tbody></table></div>`;
  }

  private renderChainScreen(song: AnyChipSong) {
    const chain = song.chains?.[this.selChain] || song.chains?.[0];
    if (!chain) return `<p class="muted">No chain selected.</p>`;
    const rows = chain.entries
      .map((e: { phrase: number; transpose: number }, i: number) => {
        const empty = this.isEmptyPhrase(song, e.phrase);
        const pTxt = empty ? "--" : e.phrase.toString(16).toUpperCase().padStart(2, "0");
        const tTxt = (e.transpose >= 0 ? "+" : "") + String(e.transpose || 0);
        return `<tr>
          <td class="nt-idx">${i.toString(16).toUpperCase().padStart(2, "0")}</td>
          <td>
            <button type="button" class="nt-cell" data-nt-chain-slot="${i}" data-nt-open-phrase="${empty ? -1 : e.phrase}" aria-label="Step ${i} phrase ${pTxt}">${pTxt}</button>
            ${!empty ? `<button type="button" class="nt-cell" data-nt-clone-slot="${i}" title="Clone into new phrase" aria-label="Clone step ${i} phrase">cp</button>` : ""}
          </td>
          <td><button type="button" class="nt-cell" data-nt-tsp-idx="${i}" data-nt-tsp-delta="-1" aria-label="Decrease transpose step ${i}">-</button> <span class="nt-val">${tTxt}</span> <button type="button" class="nt-cell" data-nt-tsp-idx="${i}" data-nt-tsp-delta="1" aria-label="Increase transpose step ${i}">+</button></td>
        </tr>`;
      })
      .join("");
    return `<div class="nt-subbar">Chain <strong>${this.selChain.toString(16).toUpperCase().padStart(2, "0")}</strong> (click phrase to edit, -- to create, cp to clone)
      <button type="button" class="nt-mini-btn" data-nt-new-phrase="1">+ New Phrase</button>
      <button type="button" class="nt-mini-btn" data-nt-copy-chain="1">Copy</button>
      <button type="button" class="nt-mini-btn" data-nt-paste-chain="1"${this.clipChain ? "" : " disabled"}>Paste</button>
    </div>
      <div class="nt-grid-wrap"><table class="nt-grid"><thead><tr><th>STEP</th><th>PHRASE</th><th>TRANSPOSE</th></tr></thead><tbody>${rows}</tbody></table></div>`;
  }

  private renderPhraseScreen(song: AnyChipSong, spec: (typeof CONSOLE_TRACKER_SPECS)["nes"]) {
    const phr = song.phrases?.[this.selPhrase] || song.phrases?.[0];
    if (!phr) return `<p class="muted">No phrase selected.</p>`;
    const chLabel = spec.channels[this.selCh]?.label || "CH";
    const fxOpts = ["", "A", "C", "D", "E", "F", "G", "H", "K", "L", "M", "O", "P", "R", "S", "V", "W"];
    const rows = phr.steps
      .map((st: { note: number; ins: number; fxCmd: string; fxVal: number }, i: number) => {
        const nTxt = midiToName(st.note);
        const fxSel = `<select class="nt-cell" data-nt-fx-cmd="${i}" aria-label="Step ${i} FX command">${fxOpts
          .map((c) => `<option value="${c}"${st.fxCmd === c ? " selected" : ""}>${c || "-"}</option>`)
          .join("")}</select>`;
        const fxHex = (st.fxVal || 0).toString(16).toUpperCase().padStart(2, "0");
        const isSel = i === this.selStep;
        return `<tr${isSel ? ' class="nt-row-sel"' : ""}>
          <td class="nt-idx"><button type="button" class="nt-cell${isSel ? " sel" : ""}" data-nt-sel-step="${i}" aria-label="Select step ${i}">${i.toString(16).toUpperCase().padStart(2, "0")}</button></td>
          <td>
            <button type="button" class="nt-cell" data-nt-note-step="${i}" data-nt-note-delta="-1" aria-label="Step ${i} note down">-</button>
            <span class="nt-note">${nTxt}</span>
            <button type="button" class="nt-cell" data-nt-note-step="${i}" data-nt-note-delta="1" aria-label="Step ${i} note up">+</button>
            <button type="button" class="nt-cell" data-nt-note-clear="${i}" title="Clear note" aria-label="Clear step ${i} note">x</button>
          </td>
          <td><input type="number" class="nt-cell" style="width:40px" min="0" max="15" data-nt-step-ins="${i}" value="${st.ins || 0}" aria-label="Step ${i} instrument" /></td>
          <td>${fxSel} <input type="text" class="nt-cell" style="width:32px" maxlength="2" data-nt-fx-val="${i}" value="${fxHex}" aria-label="Step ${i} FX value hex" /></td>
        </tr>`;
      })
      .join("");
    return `<div class="nt-subbar">${chLabel} · Phrase <strong>${this.selPhrase.toString(16).toUpperCase().padStart(2, "0")}</strong> · QWERTY Oct ${this.pianoOctave} ([/]) · Del clears
      <button type="button" class="nt-mini-btn" data-nt-oct="-1">Oct-</button>
      <button type="button" class="nt-mini-btn" data-nt-oct="1">Oct+</button>
      <button type="button" class="nt-mini-btn" data-nt-copy-phrase="1">Copy</button>
      <button type="button" class="nt-mini-btn" data-nt-paste-phrase="1"${this.clipPhrase ? "" : " disabled"}>Paste</button>
    </div>
      <div class="nt-grid-wrap"><table class="nt-grid"><thead><tr><th>STEP</th><th>NOTE</th><th>INS</th><th>FX</th></tr></thead><tbody>${rows}</tbody></table></div>`;
  }

  private renderInstrScreen(song: AnyChipSong, spec: (typeof CONSOLE_TRACKER_SPECS)["nes"]) {
    const list = song.instruments || [];
    const ins = list[this.selIns] || list[0];
    if (!ins) return `<p class="muted">No instruments.</p>`;
    const picker = list
      .map(
        (x: { name: string }, i: number) =>
          `<button type="button" class="nt-mini-btn${i === this.selIns ? " active" : ""}" data-nt-sel-ins="${i}">${i.toString(16).toUpperCase().padStart(2, "0")} ${this.esc(x.name)}</button>`,
      )
      .join("");

    let controls = "";
    if (this.sys === "gb") {
      controls = `
        <div class="nt-prop-grid">
          <label>Channel <strong>${ins.channel || "PU1"}</strong></label>
          <label>Duty Cycle <select data-nt-ins-field="duty">${[0, 1, 2, 3].map((d) => `<option value="${d}"${(ins.duty ?? 2) === d ? " selected" : ""}>${["12.5%", "25%", "50%", "75%"][d]}</option>`).join("")}</select></label>
          <label>Wave RAM Preset <select data-nt-ins-str="wavePreset">${["acid", "sub", "saw", "organ", "bit"].map((w) => `<option value="${w}"${(ins.wavePreset || "acid") === w ? " selected" : ""}>${w.toUpperCase()}</option>`).join("")}</select></label>
          <label>7-Bit Metallic Noise <input type="checkbox" data-nt-ins-bool="metallic"${ins.metallic ? " checked" : ""} /></label>
        </div>`;
    } else if (this.sys === "nes") {
      controls = `
        <div class="nt-prop-grid">
          <label>Channel <strong>${ins.channel || "PU1"}</strong></label>
          <label>Duty Cycle <select data-nt-ins-field="duty">${[0, 1, 2, 3].map((d) => `<option value="${d}"${(ins.duty ?? 2) === d ? " selected" : ""}>${["12.5%", "25%", "50%", "75%"][d]}</option>`).join("")}</select></label>
          <label>93-Step Metallic Noise <input type="checkbox" data-nt-ins-bool="metallic"${ins.metallic ? " checked" : ""} /></label>
          <label>TRI Linear Gate <input type="checkbox" data-nt-ins-bool="gateLastFrame"${ins.gateLastFrame !== false ? " checked" : ""} /></label>
        </div>`;
    } else if (this.sys === "gen") {
      controls = `
        <div class="nt-prop-grid">
          <label>YM2612 Algorithm (0-7) <input type="number" min="0" max="7" data-nt-ins-field="algo" value="${ins.algo ?? 4}" /></label>
          <label>Feedback (0-7) <input type="number" min="0" max="7" data-nt-ins-field="fb" value="${ins.fb ?? 4}" /></label>
          <div class="nt-algo-diag">${FM_ALGO_DIAGRAMS[ins.algo ?? 4] || ""}</div>
        </div>`;
    } else if (this.sys === "sid") {
      controls = `
        <div class="nt-prop-grid">
          <label>Waveform <select data-nt-ins-field="wave">
            <option value="17"${ins.wave === 0x11 ? " selected" : ""}>Triangle</option>
            <option value="33"${ins.wave === 0x21 ? " selected" : ""}>Sawtooth</option>
            <option value="65"${ins.wave === 0x41 ? " selected" : ""}>Pulse</option>
            <option value="97"${ins.wave === 0x61 ? " selected" : ""}>Saw+Pulse (Combined)</option>
          </select></label>
          <label>Ring Mod <input type="checkbox" data-nt-ins-bool="ring"${ins.ring ? " checked" : ""} /></label>
          <label>Hard Sync <input type="checkbox" data-nt-ins-bool="sync"${ins.sync ? " checked" : ""} /></label>
          <label>Mux Snare <input type="checkbox" data-nt-ins-bool="muxSnare"${ins.muxSnare ? " checked" : ""} /></label>
          <label>Mux Kick <input type="checkbox" data-nt-ins-bool="muxKick"${ins.muxKick ? " checked" : ""} /></label>
        </div>`;
    } else {
      controls = `
        <div class="nt-prop-grid">
          <label>SN76489 CH3-Linked Periodic Bass <input type="checkbox" data-nt-ins-bool="periodicLink"${ins.periodicLink ? " checked" : ""} /></label>
          <label>Vol Macro <code>${(ins.volTable || []).join(" ")}</code></label>
        </div>`;
    }

    return `<div class="nt-subbar">${spec.name} Instruments (${list.length}/16)
      ${list.length < 16 ? `<button type="button" class="nt-mini-btn" data-nt-add-ins="1">+ Clone Ins</button>` : ""}
    </div>
      <div class="nt-ins-bar">${picker}</div>
      ${controls}`;
  }

  private renderTableScreen(song: AnyChipSong) {
    ensureTablesAndGrooves(song);
    const tbl = song.tables[this.selTable] || song.tables[0];
    if (!tbl) return `<p class="muted">No tables.</p>`;
    const picker = Array.from({ length: 16 }, (_, i) => {
      const hex = i.toString(16).toUpperCase().padStart(2, "0");
      return `<button type="button" class="nt-mini-btn${i === this.selTable ? " active" : ""}" data-nt-sel-tbl="${i}">${hex}</button>`;
    }).join("");
    const cmdOpts = ["", "C", "E", "H", "P", "V", "W"];
    const rows = tbl.rows
      .slice(0, 16)
      .map(
        (r: { vol: number; tsp: number; cmd1: string; val1: number }, i: number) =>
          `<tr>
            <td class="nt-idx">${i.toString(16).toUpperCase().padStart(2, "0")}</td>
            <td><input type="number" class="nt-cell" style="width:46px" min="0" max="15" data-nt-tbl-row="${i}" data-nt-tbl-col="vol" value="${r.vol || 0}" aria-label="Table row ${i} volume" /></td>
            <td><input type="number" class="nt-cell" style="width:48px" min="-24" max="24" data-nt-tbl-row="${i}" data-nt-tbl-col="tsp" value="${r.tsp || 0}" aria-label="Table row ${i} transpose" /></td>
            <td><select class="nt-cell" data-nt-tbl-row="${i}" data-nt-tbl-col="cmd1" aria-label="Table row ${i} command">${cmdOpts.map((c) => `<option value="${c}"${(r.cmd1 || "") === c ? " selected" : ""}>${c || "---"}</option>`).join("")}</select></td>
          </tr>`,
      )
      .join("");
    return `<div class="nt-subbar">60 Hz Macro Table <strong>${this.selTable.toString(16).toUpperCase().padStart(2, "0")}</strong> (trigger with FX A${this.selTable.toString(16).toUpperCase().padStart(2, "0")})</div>
      <div class="nt-ins-bar">${picker}</div>
      <div class="nt-grid-wrap"><table class="nt-grid"><thead><tr><th>ROW</th><th>VOL</th><th>TSP</th><th>CMD</th></tr></thead><tbody>${rows}</tbody></table></div>`;
  }

  private renderGrooveScreen(song: AnyChipSong) {
    ensureTablesAndGrooves(song);
    const picker = Array.from({ length: 8 }, (_, i) => {
      return `<button type="button" class="nt-mini-btn${i === this.selGroove ? " active" : ""}" data-nt-sel-grv="${i}">G0${i}</button>`;
    }).join("");
    const g = song.grooves[this.selGroove] || [6, 6];
    return `<div class="nt-subbar">Groove <strong>0${this.selGroove}</strong> (Ticks per 16th-note step; trigger with FX G0${this.selGroove})</div>
      <div class="nt-ins-bar">${picker}</div>
      <div class="nt-prop-grid">
        <button type="button" class="nt-mini-btn" data-nt-groove="6,6">Straight (6 / 6)</button>
        <button type="button" class="nt-mini-btn" data-nt-groove="7,5">Swing (7 / 5)</button>
        <button type="button" class="nt-mini-btn" data-nt-groove="8,4">Heavy Shuffle (8 / 4)</button>
        <button type="button" class="nt-mini-btn" data-nt-groove="9,3">Triplet (9 / 3)</button>
        <label>Custom Ticks <input type="text" class="nt-cell" style="width:120px" data-nt-groove-edit="1" value="${g.join(",")}" /></label>
        <div class="nt-val">Active: [${g.join(" / ")}]</div>
      </div>`;
  }

  private renderHwScreen(song: AnyChipSong, spec: (typeof CONSOLE_TRACKER_SPECS)["nes"]) {
    const hw = song.hwConfig || {};
    if (this.sys === "gb") {
      const wave32: number[] = Array.isArray(hw.customWave) && hw.customWave.length === 32
        ? hw.customWave
        : (() => {
            const bytes = GB_WAVE_PRESETS[(hw.wavePreset || "acid") as keyof typeof GB_WAVE_PRESETS] || GB_WAVE_PRESETS.acid;
            const arr: number[] = [];
            for (const b of bytes) { arr.push((b >> 4) & 0x0f, b & 0x0f); }
            return arr;
          })();
      const bars = wave32.map((v, i) => `<rect x="${i * 12}" y="${(15 - v) * 5}" width="10" height="${Math.max(4, (v + 1) * 5)}" fill="var(--nt-accent)" opacity="0.88" data-nt-wave-idx="${i}" />`).join("");
      return `<div class="nt-subbar">${spec.name} · DMG-01 Wave RAM Synth ($FF30-$FF3F) & Hardware Sweep</div>
        <div class="nt-prop-grid">
          <label>Wave RAM Bank <select data-nt-hw-str="wavePreset">
            ${["acid", "sub", "saw", "organ", "bit"].map((w) => `<option value="${w}"${(hw.wavePreset || "acid") === w ? " selected" : ""}>${w.toUpperCase()}</option>`).join("")}
          </select></label>
          <label>CH1 Hardware Pitch Sweep ($FF10) <input type="checkbox" data-nt-hw-bool="ch1Sweep"${hw.ch1Sweep ? " checked" : ""} /></label>
          <label>7-Bit Metallic Noise Mode ($FF22) <input type="checkbox" data-nt-hw-bool="metallicNoise"${hw.metallicNoise ? " checked" : ""} /></label>
        </div>
        <div style="margin-top:8px"><svg id="nt-wave-svg" viewBox="0 0 384 80" style="width:100%;max-width:460px;height:96px;background:#0a0e12;border:1px solid rgba(255,255,255,0.14);border-radius:6px;cursor:crosshair">${bars}</svg>
        <div class="muted" style="font-size:11px;margin-top:4px">Click/drag inside the 32-step $FF30 wave editor to sculpt custom DMG Wave RAM.</div></div>`;
    }
    if (this.sys === "nes") {
      const kit = hw.dpcmKit || {};
      return `<div class="nt-subbar">${spec.name} · 2A03 1-Bit DPCM Sample Bank ($C000 Kick / $C140 Snare / $C280 Sunsoft Bass)</div>
        <div class="nt-prop-grid">
          <label>Active DMC Kit <strong>${this.esc(hw.dmcKit || "SUNSOFT-1BIT")}</strong></label>
          <label>Kick Pitch (90-320 Hz) <input type="number" min="90" max="320" data-nt-dpcm="kickPitch" value="${kit.kickPitch ?? 190}" /></label>
          <label>Snare Grit (0.2-1.0) <input type="number" step="0.05" min="0.2" max="1.0" data-nt-dpcm="snareNoise" value="${kit.snareNoise ?? 0.65}" /></label>
          <label>Sunsoft Bass (55-220 Hz) <input type="number" min="55" max="220" data-nt-dpcm="bassPitch" value="${kit.bassPitch ?? 110}" /></label>
          <label>93-Step Metallic Toms <input type="checkbox" data-nt-hw-bool="metallicToms"${hw.metallicToms !== false ? " checked" : ""} /></label>
        </div>
        <p class="muted" style="margin-top:8px">Exports a bootable 40 KiB interactive .NES cartridge (PPU text UI + Controller 1 mute/play) AND 6502 .NSF with real $C000 1-bit DPCM bank.</p>`;
    }
    if (this.sys === "gen") {
      const p = song.instruments?.[this.selIns] || song.instruments?.[0];
      const presetBtns = GENESIS_FM_PRESETS.map((pr, idx) =>
        `<button type="button" class="nt-mini-btn" data-nt-fm-preset="${idx}">${this.esc(pr.name)}</button>`,
      ).join("");
      const opRows = [0, 1, 2, 3]
        .map(
          (op) => `<tr>
            <td>OP${op + 1}</td>
            <td><input type="number" class="nt-cell" style="width:40px" min="0" max="15" data-nt-op-idx="${op}" data-nt-op-key="mul" value="${p?.mul?.[op] ?? 1}" /></td>
            <td><input type="number" class="nt-cell" style="width:36px" min="0" max="7" data-nt-op-idx="${op}" data-nt-op-key="dt" value="${p?.dt?.[op] ?? 0}" /></td>
            <td><input type="number" class="nt-cell" style="width:44px" min="0" max="127" data-nt-op-idx="${op}" data-nt-op-key="tl" value="${p?.tl?.[op] ?? 16}" /></td>
            <td><input type="number" class="nt-cell" style="width:36px" min="0" max="3" data-nt-op-idx="${op}" data-nt-op-key="rs" value="${p?.rs?.[op] ?? 0}" /></td>
            <td><input type="number" class="nt-cell" style="width:40px" min="0" max="31" data-nt-op-idx="${op}" data-nt-op-key="ar" value="${p?.ar?.[op] ?? 31}" /></td>
            <td><input type="number" class="nt-cell" style="width:40px" min="0" max="31" data-nt-op-idx="${op}" data-nt-op-key="dr" value="${p?.dr?.[op] ?? 8}" /></td>
            <td><input type="number" class="nt-cell" style="width:40px" min="0" max="31" data-nt-op-idx="${op}" data-nt-op-key="sr" value="${p?.sr?.[op] ?? 2}" /></td>
            <td><input type="number" class="nt-cell" style="width:38px" min="0" max="15" data-nt-op-idx="${op}" data-nt-op-key="sl" value="${p?.sl?.[op] ?? 2}" /></td>
            <td><input type="number" class="nt-cell" style="width:38px" min="0" max="15" data-nt-op-idx="${op}" data-nt-op-key="rr" value="${p?.rr?.[op] ?? 6}" /></td>
            <td><input type="number" class="nt-cell" style="width:38px" min="0" max="15" data-nt-op-idx="${op}" data-nt-op-key="ssg" value="${p?.ssg?.[op] ?? 0}" /></td>
          </tr>`,
        )
        .join("");
      const dacPreset = hw.dacKit?.preset || "PUNCH";
      return `<div class="nt-subbar">${spec.name} · YM2612 4-Op FM Matrix + 8 Presets + DAC Kit (${this.esc(p?.name || "FM1")})</div>
        <div class="nt-ins-bar">${presetBtns}</div>
        <div class="nt-algo-diag">${FM_ALGO_DIAGRAMS[p?.algo ?? 4] || ""}</div>
        <div class="nt-prop-grid">
          <label>Global LFO Enable <input type="checkbox" data-nt-hw-bool="lfoEnable"${hw.lfoEnable !== false ? " checked" : ""} /></label>
          <label>FM6 DAC Kit <select data-nt-dac-preset="1">
            ${["PUNCH", "808", "CRUNCH"].map((d) => `<option value="${d}"${dacPreset === d ? " selected" : ""}>${d}</option>`).join("")}
          </select></label>
          <label>AMS (0-3) <input type="number" min="0" max="3" data-nt-ins-field="ams" value="${p?.ams ?? 0}" /></label>
          <label>FMS (0-7) <input type="number" min="0" max="7" data-nt-ins-field="fms" value="${p?.fms ?? 0}" /></label>
          <label>Pan ($B4) <select data-nt-ins-field="pan">
            <option value="192"${(p?.pan ?? 192) === 192 ? " selected" : ""}>L+R Center</option>
            <option value="128"${p?.pan === 128 ? " selected" : ""}>Hard Left</option>
            <option value="64"${p?.pan === 64 ? " selected" : ""}>Hard Right</option>
          </select></label>
          <label>Ch3 Special Mode <input type="checkbox" data-nt-hw-bool="ch3Special"${hw.ch3Special ? " checked" : ""} /></label>
        </div>
        <div class="nt-grid-wrap"><table class="nt-grid"><thead><tr><th>OP</th><th>MUL</th><th>DT</th><th>TL</th><th>RS</th><th>AR</th><th>D1R</th><th>D2R</th><th>SL</th><th>RR</th><th>SSG</th></tr></thead><tbody>${opRows}</tbody></table></div>`;
    }
    if (this.sys === "sid") {
      const fc = hw.filterCutoff ?? 1280;
      const res = hw.filterRes ?? 11;
      const route = hw.filterRoute ?? 0x05;
      const fMode = hw.filterMode || "LP";
      const cutX = Math.round((fc / 2047) * 320);
      const qH = Math.round((res / 15) * 32);
      const pathD = fMode === "HP"
        ? `M 0 70 Q ${Math.max(10, cutX - 20)} 70 ${cutX} ${32 - qH} T 320 26`
        : fMode === "BP"
        ? `M 0 70 L ${Math.max(10, cutX - 50)} 70 Q ${cutX} ${Math.max(6, 36 - qH)} ${Math.min(310, cutX + 50)} 70 L 320 70`
        : `M 0 28 L ${Math.max(10, cutX - 24)} 28 Q ${cutX} ${Math.max(4, 28 - qH)} ${Math.min(320, cutX + 42)} 70 L 320 70`;
      return `<div class="nt-subbar">${spec.name} · MOS 6581 / 8580 SVF Filter ($D415-$D418)</div>
        <svg viewBox="0 0 320 80" style="width:100%;max-width:420px;height:86px;background:#0a0e12;border:1px solid rgba(255,255,255,0.14);border-radius:6px;margin-bottom:8px">
          <path d="${pathD}" fill="none" stroke="var(--nt-accent)" stroke-width="2.5" />
          <line x1="${cutX}" y1="0" x2="${cutX}" y2="80" stroke="var(--nt-accent)" stroke-dasharray="3,3" opacity="0.55" />
        </svg>
        <div class="nt-prop-grid">
          <label>Silicon <select data-nt-hw-str="chipModel">
            <option value="6581"${(hw.chipModel || "6581") === "6581" ? " selected" : ""}>MOS 6581 (Warm Analog)</option>
            <option value="8580"${hw.chipModel === "8580" ? " selected" : ""}>CSG 8580 (Clean Digital)</option>
          </select></label>
          <label>Mode <select data-nt-hw-str="filterMode">
            <option value="LP"${fMode === "LP" ? " selected" : ""}>Low-Pass (LP)</option>
            <option value="BP"${fMode === "BP" ? " selected" : ""}>Band-Pass (BP)</option>
            <option value="HP"${fMode === "HP" ? " selected" : ""}>High-Pass (HP)</option>
            <option value="NOTCH"${fMode === "NOTCH" ? " selected" : ""}>Notch (LP+HP)</option>
          </select></label>
          <label>Cutoff (0-2047) <input type="number" min="0" max="2047" data-nt-hw-num="filterCutoff" value="${fc}" /></label>
          <label>Resonance (0-15) <input type="number" min="0" max="15" data-nt-hw-num="filterRes" value="${res}" /></label>
          <label>Route V1 <input type="checkbox" data-nt-sid-route="1"${(route & 1) ? " checked" : ""} /></label>
          <label>Route V2 <input type="checkbox" data-nt-sid-route="2"${(route & 2) ? " checked" : ""} /></label>
          <label>Route V3 <input type="checkbox" data-nt-sid-route="4"${(route & 4) ? " checked" : ""} /></label>
          <label>Hard Restart <input type="checkbox" data-nt-hw-bool="hardRestart"${hw.hardRestart !== false ? " checked" : ""} /></label>
          <label>Multispeed <select data-nt-hw-num="multispeed">
            <option value="1"${(hw.multispeed ?? 1) === 1 ? " selected" : ""}>1x (60 Hz)</option>
            <option value="2"${hw.multispeed === 2 ? " selected" : ""}>2x (120 Hz)</option>
          </select></label>
        </div>
        <p class="muted" style="margin-top:8px">Exports both PSID v2 (.SID) and bootable C64 (.PRG) with VIC-II UI + Joystick Port 2 live filter control.</p>`;
    }
    const custRegs: number[] = Array.isArray(hw.opllCustomRegs) && hw.opllCustomRegs.length === 8
      ? hw.opllCustomRegs
      : [0x21, 0x61, 0x1e, 0x07, 0xf3, 0xf2, 0x73, 0x62];
    const patchOpts = OPLL_PATCH_NAMES.map((nm, idx) => `<option value="${idx}"${(hw.opllPatch ?? 3) === idx ? " selected" : ""}>${idx}: ${nm}</option>`).join("");
    const regInputs = custRegs.map((v, r) => `<label style="display:inline-flex;align-items:center;gap:4px">$0${r}<input type="text" class="nt-cell" style="width:36px" maxlength="2" data-nt-opll-reg="${r}" value="${v.toString(16).toUpperCase().padStart(2, "0")}" /></label>`).join(" ");
    return `<div class="nt-subbar">${spec.name} · SN76489 CH3-Link + Full Japanese SMS YM2413 OPLL 9-Ch FM</div>
      <div class="nt-prop-grid">
        <label>CH3-Linked Periodic Sub-Bass (0xE3) <input type="checkbox" data-nt-hw-bool="ch3PeriodicBass"${hw.ch3PeriodicBass !== false ? " checked" : ""} /></label>
        <label>YM2413 OPLL 9-Ch FM Enable <input type="checkbox" data-nt-hw-bool="ym2413Enable"${hw.ym2413Enable ? " checked" : ""} /></label>
        <label>OPLL Rhythm Mode (5-Voice FM Drums) <input type="checkbox" data-nt-hw-bool="opllRhythm"${hw.opllRhythm !== false ? " checked" : ""} /></label>
        <label>OPLL Patch (0=User, 1-15 Preset) <select data-nt-hw-num="opllPatch">${patchOpts}</select></label>
      </div>
      <div style="margin-top:8px;font-size:12px">User Patch Registers ($00-$07 hex): ${regInputs}</div>
      <p class="muted" style="margin-top:8px">Exports bootable 32 KiB Z80 .SMS cartridge (VDP Mode 4 UI + Joypad $DC + TMR SEGA checksum) & .VGM.</p>`;
  }

  private bindEvents() {
    const song = this.songs[this.sys];
    const spec = CONSOLE_TRACKER_SPECS[this.sys];

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-sys]").forEach((b) => {
      b.addEventListener("click", () => this.switchSys(b.dataset.ntSys as NativeTrackerSys));
    });
    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-scr]").forEach((b) => {
      b.addEventListener("click", () => {
        this.screen = b.dataset.ntScr as ScreenId;
        this.render();
      });
    });
    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-adapt]").forEach((b) => {
      b.addEventListener("click", () => this.adaptFromCurrentTo(b.dataset.ntAdapt as NativeTrackerSys));
    });
    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-play]").forEach((b) => {
      b.addEventListener("click", () => void this.togglePlayLive());
    });
    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-export]").forEach((b) => {
      b.addEventListener("click", () => this.exportHardware(b.dataset.ntExport === "secondary"));
    });

    const titleIn = this.root.querySelector<HTMLInputElement>("#nt-title-input");
    titleIn?.addEventListener("change", () => {
      song.title = titleIn.value.trim().slice(0, 24) || "UNTITLED";
      this.onSongMutated();
    });
    const bpmIn = this.root.querySelector<HTMLInputElement>("#nt-bpm-input");
    bpmIn?.addEventListener("change", () => {
      song.bpm = Math.max(70, Math.min(200, parseInt(bpmIn.value, 10) || 128));
      this.onSongMutated();
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-save-json]").forEach((b) => {
      b.addEventListener("click", () => {
        const encoded = new TextEncoder().encode(JSON.stringify(song, null, 2));
        this.cb.onDownload(encoded, song.title || `${this.sys}-song`, "json");
        this.statusText = `Saved ${song.title || this.sys}.json`;
        this.render();
      });
    });

    const loadJsonInput = this.root.querySelector<HTMLInputElement>("#nt-load-json-input");
    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-load-json]").forEach((b) => {
      b.addEventListener("click", () => loadJsonInput?.click());
    });
    loadJsonInput?.addEventListener("change", () => {
      const file = loadJsonInput.files?.[0];
      if (!file) return;
      void file.text().then((txt) => {
        try {
          const parsed = JSON.parse(txt);
          if (!parsed || typeof parsed !== "object" || !Array.isArray(parsed.songRows) || !Array.isArray(parsed.phrases)) {
            throw new Error("Invalid native tracker song JSON");
          }
          const targetSys: NativeTrackerSys = ALL_SYS.includes(parsed.sys) ? parsed.sys : this.sys;
          parsed.sys = targetSys;
          this.songs[targetSys] = ensureTablesAndGrooves(parsed);
          this.sys = targetSys;
          this.selCh = 0;
          this.selChain = 0;
          this.selPhrase = 0;
          this.selStep = 0;
          this.selIns = 0;
          this.onSongMutated();
          this.statusText = `Loaded "${parsed.title || file.name}" into ${CONSOLE_TRACKER_SPECS[targetSys].name}`;
        } catch (err) {
          this.statusText = `Load failed: ${(err as Error).message}`;
        }
        loadJsonInput.value = "";
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-reset-song]").forEach((b) => {
      b.addEventListener("click", () => {
        this.songs[this.sys] = ensureTablesAndGrooves(createNativeSong(this.sys));
        this.selCh = 0;
        this.selChain = 0;
        this.selPhrase = 0;
        this.selStep = 0;
        this.selIns = 0;
        this.onSongMutated();
        this.statusText = `Reset ${CONSOLE_TRACKER_SPECS[this.sys].name} song to starter template`;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-add-row]").forEach((b) => {
      b.addEventListener("click", () => {
        song.songRows = song.songRows || [];
        if (song.songRows.length < 32) {
          song.songRows.push(new Array(spec.channels.length).fill(-1));
          this.onSongMutated();
          this.statusText = `Added song row ${song.songRows.length - 1}`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-song-ch]").forEach((b) => {
      b.addEventListener("click", () => {
        const rIdx = parseInt(b.dataset.ntSongRow || "0", 10);
        this.selCh = parseInt(b.dataset.ntSongCh || "0", 10);
        let cid = parseInt(b.dataset.ntSongCid || "-1", 10);
        if (this.isEmptyChain(song, cid)) {
          cid = this.createNewChain(song);
          if (song.songRows?.[rIdx]) song.songRows[rIdx][this.selCh] = cid;
          this.onSongMutated();
          this.statusText = `Created Chain ${cid.toString(16).toUpperCase().padStart(2, "0")}`;
        }
        this.selChain = cid;
        this.screen = "chain";
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-new-phrase]").forEach((b) => {
      b.addEventListener("click", () => {
        const chain = song.chains?.[this.selChain];
        if (!chain) return;
        const slot = chain.entries.findIndex((e: { phrase: number }) => this.isEmptyPhrase(song, e.phrase));
        const pid = this.createNewPhrase(song);
        if (slot >= 0) chain.entries[slot] = { phrase: pid, transpose: 0 };
        this.selPhrase = pid;
        this.selStep = 0;
        this.screen = "phrase";
        this.onSongMutated();
        this.statusText = `Created Phrase ${pid.toString(16).toUpperCase().padStart(2, "0")}`;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-open-phrase]").forEach((b) => {
      b.addEventListener("click", () => {
        const slot = parseInt(b.dataset.ntChainSlot || "0", 10);
        let pid = parseInt(b.dataset.ntOpenPhrase || "-1", 10);
        if (this.isEmptyPhrase(song, pid)) {
          const chain = song.chains?.[this.selChain];
          pid = this.createNewPhrase(song);
          if (chain?.entries?.[slot]) chain.entries[slot] = { phrase: pid, transpose: 0 };
          this.onSongMutated();
          this.statusText = `Created Phrase ${pid.toString(16).toUpperCase().padStart(2, "0")}`;
        }
        this.selPhrase = pid;
        this.selStep = 0;
        this.screen = "phrase";
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-clone-slot]").forEach((b) => {
      b.addEventListener("click", () => {
        const slot = parseInt(b.dataset.ntCloneSlot || "0", 10);
        const chain = song.chains?.[this.selChain];
        const srcPid = chain?.entries?.[slot]?.phrase;
        if (!chain || this.isEmptyPhrase(song, srcPid)) return;
        const clonedId = this.createNewPhrase(song, srcPid);
        chain.entries[slot].phrase = clonedId;
        this.selPhrase = clonedId;
        this.onSongMutated();
        this.statusText = `Cloned Phrase ${srcPid.toString(16).toUpperCase().padStart(2, "0")} -> ${clonedId.toString(16).toUpperCase().padStart(2, "0")}`;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-tsp-idx]").forEach((b) => {
      b.addEventListener("click", () => {
        const idx = parseInt(b.dataset.ntTspIdx || "0", 10);
        const delta = parseInt(b.dataset.ntTspDelta || "0", 10);
        const chain = song.chains?.[this.selChain];
        if (chain?.entries[idx]) {
          chain.entries[idx].transpose = Math.max(-24, Math.min(24, (chain.entries[idx].transpose || 0) + delta));
          this.onSongMutated();
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-sel-step]").forEach((b) => {
      b.addEventListener("click", () => {
        this.selStep = parseInt(b.dataset.ntSelStep || "0", 10) & 15;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-oct]").forEach((b) => {
      b.addEventListener("click", () => {
        this.pianoOctave = Math.max(2, Math.min(6, this.pianoOctave + parseInt(b.dataset.ntOct || "0", 10)));
        this.statusText = `Piano octave: ${this.pianoOctave}`;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-note-step]").forEach((b) => {
      b.addEventListener("click", () => {
        const step = parseInt(b.dataset.ntNoteStep || "0", 10);
        const delta = parseInt(b.dataset.ntNoteDelta || "0", 10);
        const phr = song.phrases?.[this.selPhrase];
        if (phr?.steps[step]) {
          this.selStep = step;
          const cur = phr.steps[step].note || 60;
          phr.steps[step].note = Math.max(24, Math.min(96, cur + delta));
          this.onSongMutated();
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-note-clear]").forEach((b) => {
      b.addEventListener("click", () => {
        const step = parseInt(b.dataset.ntNoteClear || "0", 10);
        const phr = song.phrases?.[this.selPhrase];
        if (phr?.steps[step]) {
          this.selStep = step;
          phr.steps[step].note = 0;
          this.onSongMutated();
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-step-ins]").forEach((el) => {
      el.addEventListener("change", () => {
        const step = parseInt(el.dataset.ntStepIns || "0", 10);
        const phr = song.phrases?.[this.selPhrase];
        if (phr?.steps[step]) {
          phr.steps[step].ins = Math.max(0, Math.min(15, parseInt(el.value, 10) || 0));
          this.onSongMutated();
        }
      });
    });

    this.root.querySelectorAll<HTMLSelectElement>("[data-nt-fx-cmd]").forEach((el) => {
      el.addEventListener("change", () => {
        const step = parseInt(el.dataset.ntFxCmd || "0", 10);
        const phr = song.phrases?.[this.selPhrase];
        if (phr?.steps[step]) {
          phr.steps[step].fxCmd = el.value;
          this.onSongMutated();
        }
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-fx-val]").forEach((el) => {
      el.addEventListener("change", () => {
        const step = parseInt(el.dataset.ntFxVal || "0", 10);
        const phr = song.phrases?.[this.selPhrase];
        if (phr?.steps[step]) {
          const parsed = parseInt(el.value.trim(), 16);
          const clamped = Number.isFinite(parsed) ? Math.max(0, Math.min(0xff, parsed)) : 0;
          phr.steps[step].fxVal = clamped;
          el.value = clamped.toString(16).toUpperCase().padStart(2, "0");
          this.onSongMutated();
        }
      });
    });

    this.root.querySelectorAll<HTMLInputElement | HTMLSelectElement>("[data-nt-tbl-row]").forEach((el) => {
      el.addEventListener("change", () => {
        const row = parseInt(el.dataset.ntTblRow || "0", 10);
        const col = el.dataset.ntTblCol || "";
        const tbl = song.tables?.[this.selTable];
        if (!tbl?.rows?.[row]) return;
        if (col === "vol") {
          const v = Math.max(0, Math.min(15, parseInt(el.value, 10) || 0));
          tbl.rows[row].vol = v;
          el.value = String(v);
        } else if (col === "tsp") {
          const v = Math.max(-24, Math.min(24, parseInt(el.value, 10) || 0));
          tbl.rows[row].tsp = v;
          el.value = String(v);
        } else if (col === "cmd1") {
          tbl.rows[row].cmd1 = el.value;
        }
        this.onSongMutated();
      });
    });

    const OP_LIMITS: Record<string, [number, number]> = {
      mul: [0, 15],
      dt: [0, 7],
      tl: [0, 127],
      rs: [0, 3],
      ar: [0, 31],
      dr: [0, 31],
      sr: [0, 31],
      sl: [0, 15],
      rr: [0, 15],
      ssg: [0, 15],
    };
    this.root.querySelectorAll<HTMLInputElement>("[data-nt-op-idx]").forEach((el) => {
      el.addEventListener("change", () => {
        const op = parseInt(el.dataset.ntOpIdx || "0", 10);
        const key = el.dataset.ntOpKey || "";
        const ins = song.instruments?.[this.selIns];
        if (ins && key) {
          if (!Array.isArray(ins[key])) ins[key] = [0, 0, 0, 0];
          const [lo, hi] = OP_LIMITS[key] || [0, 127];
          const val = Math.max(lo, Math.min(hi, parseInt(el.value, 10) || 0));
          ins[key][op] = val;
          el.value = String(val);
          this.onSongMutated();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-sel-ins]").forEach((b) => {
      b.addEventListener("click", () => {
        this.selIns = parseInt(b.dataset.ntSelIns || "0", 10);
        this.render();
      });
    });

    const INS_LIMITS: Record<string, [number, number]> = {
      duty: [0, 3],
      algo: [0, 7],
      fb: [0, 7],
      wave: [0, 255],
    };
    this.root.querySelectorAll<HTMLInputElement | HTMLSelectElement>("[data-nt-ins-field]").forEach((el) => {
      el.addEventListener("change", () => {
        const ins = song.instruments?.[this.selIns];
        const field = el.dataset.ntInsField;
        if (ins && field) {
          const [lo, hi] = INS_LIMITS[field] || [0, 255];
          const val = Math.max(lo, Math.min(hi, parseInt(el.value, 10) || 0));
          ins[field] = val;
          if (field === "duty") ins.dutyTable = [val];
          this.onSongMutated();
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLSelectElement>("[data-nt-ins-str]").forEach((el) => {
      el.addEventListener("change", () => {
        const ins = song.instruments?.[this.selIns];
        const field = el.dataset.ntInsStr;
        if (ins && field) {
          ins[field] = el.value;
          if (field === "wavePreset") {
            song.hwConfig = song.hwConfig || {};
            song.hwConfig.wavePreset = el.value;
          }
          this.onSongMutated();
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-ins-bool]").forEach((el) => {
      el.addEventListener("change", () => {
        const ins = song.instruments?.[this.selIns];
        if (ins && el.dataset.ntInsBool) {
          ins[el.dataset.ntInsBool] = el.checked;
          this.onSongMutated();
        }
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-hw-bool]").forEach((el) => {
      el.addEventListener("change", () => {
        song.hwConfig = song.hwConfig || {};
        if (el.dataset.ntHwBool) {
          song.hwConfig[el.dataset.ntHwBool] = el.checked;
          this.onSongMutated();
        }
      });
    });

    this.root.querySelectorAll<HTMLSelectElement>("[data-nt-hw-str]").forEach((el) => {
      el.addEventListener("change", () => {
        song.hwConfig = song.hwConfig || {};
        if (el.dataset.ntHwStr) {
          song.hwConfig[el.dataset.ntHwStr] = el.value;
          this.onSongMutated();
        }
      });
    });

    const HW_LIMITS: Record<string, [number, number]> = {
      filterRes: [0, 15],
      filterCutoff: [0, 2047],
      multispeed: [1, 2],
      opllPatch: [0, 15],
    };
    this.root.querySelectorAll<HTMLInputElement | HTMLSelectElement>("[data-nt-hw-num]").forEach((el) => {
      el.addEventListener("change", () => {
        song.hwConfig = song.hwConfig || {};
        const field = el.dataset.ntHwNum;
        if (field) {
          const [lo, hi] = HW_LIMITS[field] || [0, 255];
          const val = Math.max(lo, Math.min(hi, parseInt(el.value, 10) || lo));
          song.hwConfig[field] = val;
          el.value = String(val);
          this.onSongMutated();
          if (field === "filterCutoff" || field === "filterRes") this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-mute-ch]").forEach((b) => {
      b.addEventListener("click", () => {
        const ch = parseInt(b.dataset.ntMuteCh || "0", 10);
        this.muteMask ^= (1 << ch);
        if (this.isPlayingLive) this.cb.onChannelMuteMask?.(this.sys, this.muteMask);
        this.statusText = `${spec.channels[ch]?.label || "CH"} ${(this.muteMask >> ch) & 1 ? "unmuted" : "muted"}`;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-del-row]").forEach((b) => {
      b.addEventListener("click", () => {
        if (Array.isArray(song.songRows) && song.songRows.length > 1) {
          song.songRows.pop();
          this.onSongMutated();
          this.statusText = `Removed last song row (${song.songRows.length} left)`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-copy-phrase]").forEach((b) => {
      b.addEventListener("click", () => {
        const phr = song.phrases?.[this.selPhrase];
        if (phr?.steps) {
          this.clipPhrase = phr.steps.map((s: { note: number; ins: number; fxCmd: string; fxVal: number }) => ({ ...s }));
          this.statusText = `Copied Phrase ${this.selPhrase.toString(16).toUpperCase().padStart(2, "0")}`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-paste-phrase]").forEach((b) => {
      b.addEventListener("click", () => {
        const phr = song.phrases?.[this.selPhrase];
        if (phr?.steps && this.clipPhrase) {
          phr.steps = this.clipPhrase.map((s) => ({ ...s }));
          this.onSongMutated();
          this.statusText = `Pasted into Phrase ${this.selPhrase.toString(16).toUpperCase().padStart(2, "0")}`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-copy-chain]").forEach((b) => {
      b.addEventListener("click", () => {
        const chain = song.chains?.[this.selChain];
        if (chain?.entries) {
          this.clipChain = chain.entries.map((e: { phrase: number; transpose: number }) => ({ ...e }));
          this.statusText = `Copied Chain ${this.selChain.toString(16).toUpperCase().padStart(2, "0")}`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-paste-chain]").forEach((b) => {
      b.addEventListener("click", () => {
        const chain = song.chains?.[this.selChain];
        if (chain?.entries && this.clipChain) {
          chain.entries = this.clipChain.map((e) => ({ ...e }));
          this.onSongMutated();
          this.statusText = `Pasted into Chain ${this.selChain.toString(16).toUpperCase().padStart(2, "0")}`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-add-ins]").forEach((b) => {
      b.addEventListener("click", () => {
        song.instruments = song.instruments || [];
        if (song.instruments.length < 16) {
          const src = song.instruments[this.selIns] || song.instruments[0] || { name: "INS" };
          const copy = JSON.parse(JSON.stringify(src));
          copy.id = song.instruments.length;
          copy.name = `${String(src.name || "INS").slice(0, 10)}*`;
          song.instruments.push(copy);
          this.selIns = copy.id;
          this.onSongMutated();
          this.statusText = `Cloned instrument ${copy.id.toString(16).toUpperCase().padStart(2, "0")}`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-sel-tbl]").forEach((b) => {
      b.addEventListener("click", () => {
        this.selTable = Math.max(0, Math.min(15, parseInt(b.dataset.ntSelTbl || "0", 10) || 0));
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-sel-grv]").forEach((b) => {
      b.addEventListener("click", () => {
        this.selGroove = Math.max(0, Math.min(7, parseInt(b.dataset.ntSelGrv || "0", 10) || 0));
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-groove-edit]").forEach((el) => {
      el.addEventListener("change", () => {
        ensureTablesAndGrooves(song);
        const vals = el.value.split(/[\s,/]+/).map((x) => Math.max(2, Math.min(16, parseInt(x, 10) || 6))).slice(0, 8);
        if (vals.length) {
          song.grooves[this.selGroove] = vals;
          this.onSongMutated();
          this.statusText = `Groove 0${this.selGroove} set to [${vals.join(" / ")}]`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-groove]").forEach((b) => {
      b.addEventListener("click", () => {
        ensureTablesAndGrooves(song);
        song.grooves[this.selGroove] = (b.dataset.ntGroove || "6,6").split(",").map((x) => parseInt(x, 10) || 6);
        this.onSongMutated();
        this.statusText = `Groove 0${this.selGroove} set to [${song.grooves[this.selGroove].join(" / ")}]`;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-import-playing]").forEach((b) => {
      b.addEventListener("click", async () => {
        let tl: AnyChipSong | null = null;
        if (this.cb.importCurrentPlayingTimeline) {
          this.statusText = "Importing live notes from current track...";
          this.render();
          tl = await this.cb.importCurrentPlayingTimeline();
        } else {
          const gbst = this.cb.getCurrentGbstBytes?.();
          if (gbst && gbst.length >= 28) {
            tl = decodeGbstToTimeline(gbst, {
              title: this.cb.getCurrentTitle?.() || "IMPORTED",
              bpm: this.cb.getCurrentBpm?.() || 128,
            });
          }
        }
        if (!tl) {
          this.statusText = "Play a track first to import its live notes into the tracker.";
          this.render();
          return;
        }
        this.songs[this.sys] = ensureTablesAndGrooves(adaptChipSong(tl, this.sys));
        this.selCh = 0; this.selChain = 0; this.selPhrase = 0; this.selStep = 0;
        this.onSongMutated();
        this.statusText = `Imported "${tl.title || "IMPORTED"}" (${tl.bpm || 128} BPM) -> ${CONSOLE_TRACKER_SPECS[this.sys].name}`;
        this.render();
      });
    });

    this.root.querySelectorAll<HTMLButtonElement>("[data-nt-fm-preset]").forEach((b) => {
      b.addEventListener("click", () => {
        const pr = GENESIS_FM_PRESETS[parseInt(b.dataset.ntFmPreset || "0", 10)];
        if (pr && song.instruments?.[this.selIns]) {
          song.instruments[this.selIns] = {
            id: this.selIns,
            ...pr,
            mul: [...pr.mul], dt: [...pr.dt], tl: [...pr.tl], rs: [...pr.rs],
            ar: [...pr.ar], dr: [...pr.dr], sr: [...pr.sr], sl: [...pr.sl],
            rr: [...pr.rr], ssg: [...pr.ssg], tlTable: [...pr.tlTable],
          };
          this.onSongMutated();
          this.statusText = `Loaded YM2612 preset "${pr.name}" into INS ${this.selIns.toString(16).toUpperCase().padStart(2, "0")}`;
          this.render();
        }
      });
    });

    this.root.querySelectorAll<HTMLSelectElement>("[data-nt-dac-preset]").forEach((el) => {
      el.addEventListener("change", () => {
        song.hwConfig = song.hwConfig || {};
        song.hwConfig.dacKit = { ...(song.hwConfig.dacKit || {}), preset: el.value };
        this.onSongMutated();
        this.statusText = `FM6 DAC Kit set to ${el.value}`;
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-dpcm]").forEach((el) => {
      el.addEventListener("change", () => {
        song.hwConfig = song.hwConfig || {};
        song.hwConfig.dpcmKit = song.hwConfig.dpcmKit || {};
        const key = el.dataset.ntDpcm || "";
        song.hwConfig.dpcmKit[key] = parseFloat(el.value) || 0;
        this.onSongMutated();
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-sid-route]").forEach((el) => {
      el.addEventListener("change", () => {
        song.hwConfig = song.hwConfig || {};
        const bit = parseInt(el.dataset.ntSidRoute || "0", 10);
        let mask = song.hwConfig.filterRoute ?? 0x05;
        if (el.checked) mask |= bit; else mask &= ~bit;
        song.hwConfig.filterRoute = mask & 0x07;
        this.onSongMutated();
      });
    });

    this.root.querySelectorAll<HTMLInputElement>("[data-nt-opll-reg]").forEach((el) => {
      el.addEventListener("change", () => {
        song.hwConfig = song.hwConfig || {};
        if (!Array.isArray(song.hwConfig.opllCustomRegs)) {
          song.hwConfig.opllCustomRegs = [0x21, 0x61, 0x1e, 0x07, 0xf3, 0xf2, 0x73, 0x62];
        }
        const r = parseInt(el.dataset.ntOpllReg || "0", 10);
        const val = parseInt(el.value.trim(), 16);
        const clamped = Number.isFinite(val) ? Math.max(0, Math.min(255, val)) : 0;
        song.hwConfig.opllCustomRegs[r] = clamped;
        el.value = clamped.toString(16).toUpperCase().padStart(2, "0");
        this.onSongMutated();
      });
    });

    const waveSvg = this.root.querySelector<SVGSVGElement>("#nt-wave-svg");
    if (waveSvg) {
      let drawing = false;
      const paintAt = (ev: PointerEvent) => {
        const rect = waveSvg.getBoundingClientRect();
        const rx = Math.max(0, Math.min(0.999, (ev.clientX - rect.left) / Math.max(1, rect.width)));
        const ry = Math.max(0, Math.min(1, 1 - (ev.clientY - rect.top) / Math.max(1, rect.height)));
        const idx = Math.floor(rx * 32);
        const val = Math.round(ry * 15);
        song.hwConfig = song.hwConfig || {};
        if (!Array.isArray(song.hwConfig.customWave) || song.hwConfig.customWave.length !== 32) {
          const bytes = GB_WAVE_PRESETS[(song.hwConfig.wavePreset || "acid") as keyof typeof GB_WAVE_PRESETS] || GB_WAVE_PRESETS.acid;
          song.hwConfig.customWave = bytes.flatMap((b) => [(b >> 4) & 0x0f, b & 0x0f]);
        }
        song.hwConfig.customWave[idx] = val;
        const rectEl = waveSvg.querySelector<SVGRectElement>(`[data-nt-wave-idx="${idx}"]`);
        if (rectEl) {
          rectEl.setAttribute("y", String((15 - val) * 5));
          rectEl.setAttribute("height", String(Math.max(4, (val + 1) * 5)));
        }
      };
      waveSvg.addEventListener("pointerdown", (ev) => { drawing = true; waveSvg.setPointerCapture(ev.pointerId); paintAt(ev); });
      waveSvg.addEventListener("pointermove", (ev) => { if (drawing) paintAt(ev); });
      waveSvg.addEventListener("pointerup", () => {
        if (drawing) {
          drawing = false;
          this.onSongMutated();
        }
      });
    }
  }

  private esc(s: string): string {
    return String(s || "").replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c] || c));
  }
}
