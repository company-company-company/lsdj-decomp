// Standalone Bootable Game Boy (.gb), ModRetro Chromatic (.gb), and Analogue Pocket (.pocket)
// Era-Native iPod / Pocket Spotify Music Player ROM Compiler (1..32 tracks, MBC5 up to 2 MiB).
//
// Compiles exact timestamped DMG APU + Wave-RAM register writes captured from lsdj_recomp.wasm
// into a self-contained LR35902 cartridge image with a custom 2bpp pixel-art 2-screen player:
//   - Screen 0 (Now Playing): Inverted iPod Classic top status bar (Play/Pause icon, Mixtape title,
//     01/NN), rounded-corner 4-channel 28-step segmented spectrum EQ card, bold track title,
//     iPod pill progress scrubber with moving playhead thumb & live ticking M:SS / M:SS timer,
//     and inverted soft-key footer
//   - Screen 1 (Tracklist - press B anytime, zero audio dropout!): 14-row scrollable iPod menu
//     with full-width inverted dark selection highlight bar, playing speaker mark, and right-edge
//     pixel scrollbar thumb
//   - Hardware joypad controls: A/Start = Play/Pause (or pick track), B = Toggle Tracklist,
//     Up/Down = Scroll list, Left/Right = Prev/Next track, Select = Pocket Dim battery saver
//   - DMG-safe Wave RAM uploads (NR30=0 -> 16 bytes -> NR30=$80)
//   - Multi-bank MBC5 streaming (up to 32 tracks / 2 MiB!)
//   - Analogue Pocket (.pocket) patching (LCDC $FF4E bit-reversed + Pocket boot logo)

(function (G) {
  'use strict';

  const BANK_SIZE = 0x4000;
  const FRAME_T_CYCLES = 70224; // 4194304 / 59.7275
  const MAX_TRACKS = 32;
  const MAX_BANKS = 128; // 2 MiB MBC5

  const NINTENDO_LOGO = [
    0xCE,0xED,0x66,0x66,0xCC,0x0D,0x00,0x0B,0x03,0x73,0x00,0x83,0x00,0x0C,0x00,0x0D,
    0x00,0x08,0x11,0x1F,0x88,0x89,0x00,0x0E,0xDC,0xCC,0x6E,0xE6,0xDD,0xDD,0xD9,0x99,
    0xBB,0xBB,0x67,0x63,0x6E,0x0E,0xEC,0xCC,0xDD,0xDC,0x99,0x9F,0xBB,0xB9,0x33,0x3E,
  ];
  const POCKET_LOGO = [
    0x01,0x10,0xCE,0xEF,0x00,0x00,0x44,0xAA,0x00,0x74,0x00,0x18,0x11,0x95,0x00,0x34,
    0x00,0x1A,0x00,0xD5,0x00,0x22,0x00,0x69,0x6F,0xF6,0xF7,0x73,0x09,0x90,0xE1,0x10,
    0x44,0x40,0x9A,0x90,0xD5,0xD0,0x44,0x30,0xA9,0x21,0x5D,0x48,0x22,0xE0,0xF8,0x60,
  ];

  // Crisp 5x6 pixel font (index 0..44 -> normal tiles 0..44, inverted tiles 72..116!)
  // Each string has 6 rows of 5-bit binary patterns encoded as 0..31 hex pairs or 5-char '.'/'#' strings.
  const ALPHABET = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/-.:'!";
  const FONT_5X6 = {
    ' ': ['.....','.....','.....','.....','.....','.....'],
    A: ['.###.','#...#','#...#','#####','#...#','#...#'],
    B: ['####.','#...#','####.','#...#','#...#','####.'],
    C: ['.####','#....','#....','#....','#....','.####'],
    D: ['####.','#...#','#...#','#...#','#...#','####.'],
    E: ['#####','#....','####.','#....','#....','#####'],
    F: ['#####','#....','####.','#....','#....','#....'],
    G: ['.####','#....','#..##','#...#','#...#','.###.'],
    H: ['#...#','#...#','#####','#...#','#...#','#...#'],
    I: ['.###.','..#..','..#..','..#..','..#..','.###.'],
    J: ['..###','...#.','...#.','...#.','#..#.','.##..'],
    K: ['#...#','#..#.','###..','#..#.','#...#','#...#'],
    L: ['#....','#....','#....','#....','#....','#####'],
    M: ['#...#','##.##','#.#.#','#...#','#...#','#...#'],
    N: ['#...#','##..#','#.#.#','#..##','#...#','#...#'],
    O: ['.###.','#...#','#...#','#...#','#...#','.###.'],
    P: ['####.','#...#','####.','#....','#....','#....'],
    Q: ['.###.','#...#','#...#','#.#.#','#..#.','.##.#'],
    R: ['####.','#...#','####.','#.#..','#..#.','#...#'],
    S: ['.####','#....','.###.','....#','....#','####.'],
    T: ['#####','..#..','..#..','..#..','..#..','..#..'],
    U: ['#...#','#...#','#...#','#...#','#...#','.###.'],
    V: ['#...#','#...#','#...#','#...#','.#.#.','..#..'],
    W: ['#...#','#...#','#...#','#.#.#','##.##','#...#'],
    X: ['#...#','.#.#.','..#..','.#.#.','#...#','#...#'],
    Y: ['#...#','.#.#.','..#..','..#..','..#..','..#..'],
    Z: ['#####','...#.','..#..','.#...','#....','#####'],
    '0': ['.###.','#..##','#.#.#','##..#','#...#','.###.'],
    '1': ['..#..','.##..','..#..','..#..','..#..','.###.'],
    '2': ['.###.','#...#','...#.','..#..','.#...','#####'],
    '3': ['####.','....#','.###.','....#','....#','####.'],
    '4': ['#..#.','#..#.','#####','...#.','...#.','...#.'],
    '5': ['#####','#....','####.','....#','....#','####.'],
    '6': ['.###.','#....','####.','#...#','#...#','.###.'],
    '7': ['#####','...#.','..#..','.#...','.#...','.#...'],
    '8': ['.###.','#...#','.###.','#...#','#...#','.###.'],
    '9': ['.###.','#...#','.####','....#','...#.','.###.'],
    '/': ['....#','...#.','..#..','.#...','#....','.....'],
    '-': ['.....','.....','#####','.....','.....','.....'],
    '.': ['.....','.....','.....','.....','.##..','.##..'],
    ':': ['.....','..#..','.....','.....','..#..','.....'],
    "'": ['..#..','..#..','.....','.....','.....','.....'],
    '!': ['..#..','..#..','..#..','..#..','.....','..#..'],
  };

  // Special tile indices (0..127 -> 2048 bytes in Bank 0 -> VRAM $8000..$87FF)
  const INV_OFFSET     = 72; // add 72 to any font tile (0..42) to get its crisp inverted iPod tile!
  const TILE_SPACE     = 0;
  const TILE_DIGIT0    = ALPHABET.indexOf('0'); // 27
  const TILE_COLON     = ALPHABET.indexOf(':'); // 40

  const TILE_BOX_TL    = 45;
  const TILE_BOX_TR    = 46;
  const TILE_BOX_BL    = 47;
  const TILE_BOX_BR    = 48;
  const TILE_BOX_T     = 49;
  const TILE_BOX_B     = 50;
  const TILE_BOX_L     = 51;
  const TILE_BOX_R     = 52;
  const TILE_HDR_RULE  = 53;

  const TILE_PROG_FILL = 54; // filled pill segment
  const TILE_PROG_HEAD = 55; // rounded playhead knob
  const TILE_PROG_RAIL = 56; // crisp hollow iPod scrubber rail
  const TILE_PROG_LCAP = 57; // left rounded cap (filled)
  const TILE_PROG_RCAP = 58; // right rounded cap (unfilled)

  const TILE_ICO_PLAY  = 59; // dark play triangle on light bg
  const TILE_ICO_PAUSE = 60; // dark pause bars on light bg
  const TILE_ICO_NOTE  = 61; // music note icon on light bg
  const TILE_SCR_RAIL  = 62; // right-edge scrollbar track
  const TILE_SCR_THUMB = 63; // right-edge scrollbar thumb

  // Segmented vertical EQ tiles: 64 = dim background segments, 65..71 = 1..7 active level slices
  const TILE_EQ_BASE   = 64;

  // Inverted UI icons (light shade 0 on dark shade 3!)
  const TILE_INV_SPACE = 72;
  const TILE_INV_PLAY  = 117;
  const TILE_INV_PAUSE = 118;
  const TILE_INV_BACK  = 119;
  const TILE_INV_NOTE  = 120;
  const TILE_INV_CHEV  = 121; // '>' cursor arrow on inverted row

  function writeTilePixels(buf, tileIdx, fn) {
    const base = tileIdx * 16;
    for (let y = 0; y < 8; y++) {
      let lo = 0;
      let hi = 0;
      for (let x = 0; x < 8; x++) {
        const shade = fn(x, y) & 3;
        if (shade & 1) lo |= 1 << (7 - x);
        if (shade & 2) hi |= 1 << (7 - x);
      }
      buf[base + y * 2] = lo;
      buf[base + y * 2 + 1] = hi;
    }
  }

  function writeBitmapTile(buf, tileIdx, rows8, fgShade, bgShade) {
    writeTilePixels(buf, tileIdx, (x, y) => (rows8[y] && rows8[y][x] === '#' ? fgShade : bgShade));
  }

  function makeTileset() {
    const out = new Uint8Array(128 * 16); // 2048 bytes (128 tiles)

    // 1. Font tiles 0..42 (Shade 3 on Shade 0) AND inverted tiles 72..114 (Shade 0 on Shade 3)
    for (let i = 0; i < ALPHABET.length; i++) {
      const ch = ALPHABET[i];
      const g = FONT_5X6[ch] || FONT_5X6[' '];
      const rows8 = [
        '........',
        '.' + g[0] + '..',
        '.' + g[1] + '..',
        '.' + g[2] + '..',
        '.' + g[3] + '..',
        '.' + g[4] + '..',
        '.' + g[5] + '..',
        '........',
      ];
      writeBitmapTile(out, i, rows8, 3, 0);
      writeBitmapTile(out, i + INV_OFFSET, rows8, 0, 3);
    }

    // 2. Rounded 1px Visualizer Card Frame (Shade 2 crisp corners & edges)
    writeTilePixels(out, TILE_BOX_TL, (x, y) => ((y === 3 && x >= 5) || (x === 4 && y >= 4) ? 2 : 0));
    writeTilePixels(out, TILE_BOX_TR, (x, y) => ((y === 3 && x <= 2) || (x === 3 && y >= 4) ? 2 : 0));
    writeTilePixels(out, TILE_BOX_BL, (x, y) => ((y === 4 && x >= 5) || (x === 4 && y <= 3) ? 2 : 0));
    writeTilePixels(out, TILE_BOX_BR, (x, y) => ((y === 4 && x <= 2) || (x === 3 && y <= 3) ? 2 : 0));
    writeTilePixels(out, TILE_BOX_T,  (_x, y) => (y === 3 ? 2 : 0));
    writeTilePixels(out, TILE_BOX_B,  (_x, y) => (y === 4 ? 2 : 0));
    writeTilePixels(out, TILE_BOX_L,  (x, _y) => (x === 4 ? 2 : 0));
    writeTilePixels(out, TILE_BOX_R,  (x, _y) => (x === 3 ? 2 : 0));
    writeTilePixels(out, TILE_HDR_RULE, (_x, y) => (y === 0 ? 2 : y === 1 ? 1 : 0));

    // 3. Authentic iPod Classic Scrubber Bar Tiles (54..58)
    writeTilePixels(out, TILE_PROG_FILL, (_x, y) => (y >= 2 && y <= 5 ? 3 : 0));
    writeTilePixels(out, TILE_PROG_HEAD, (x, y) => {
      if (y === 1 || y === 6) return x >= 2 && x <= 5 ? 3 : 0;
      if (y >= 2 && y <= 5) return x >= 1 && x <= 6 ? (x >= 3 && x <= 4 && y >= 3 && y <= 4 ? 0 : 3) : 2;
      return 0;
    });
    writeTilePixels(out, TILE_PROG_RAIL, (_x, y) => (y === 2 || y === 5 ? 2 : y === 3 || y === 4 ? 1 : 0));
    writeTilePixels(out, TILE_PROG_LCAP, (x, y) => {
      if (x < 2) return 0;
      if (x === 2) return y >= 3 && y <= 4 ? 3 : 0;
      return y >= 2 && y <= 5 ? 3 : 0;
    });
    writeTilePixels(out, TILE_PROG_RCAP, (x, y) => {
      if (x > 5) return 0;
      if (x === 5) return y >= 3 && y <= 4 ? 2 : 0;
      return y === 2 || y === 5 ? 2 : y === 3 || y === 4 ? 1 : 0;
    });

    // 4. Pixel UI Icons (Play, Pause, Note, Back Chevron, Scrollbar)
    const ICO_PLAY = [
      '........',
      '..#.....',
      '..###...',
      '..#####.',
      '..#####.',
      '..###...',
      '..#.....',
      '........',
    ];
    const ICO_PAUSE = [
      '........',
      '.##..##.',
      '.##..##.',
      '.##..##.',
      '.##..##.',
      '.##..##.',
      '.##..##.',
      '........',
    ];
    const ICO_NOTE = [
      '........',
      '...####.',
      '...#..#.',
      '...#..#.',
      '.###.##.',
      '.##..##.',
      '........',
      '........',
    ];
    const ICO_BACK = [
      '........',
      '....#...',
      '...##...',
      '..###...',
      '...##...',
      '....#...',
      '........',
      '........',
    ];
    const ICO_CHEV = [
      '........',
      '..#.....',
      '...#....',
      '....#...',
      '...#....',
      '..#.....',
      '........',
      '........',
    ];
    writeBitmapTile(out, TILE_ICO_PLAY, ICO_PLAY, 3, 0);
    writeBitmapTile(out, TILE_ICO_PAUSE, ICO_PAUSE, 3, 0);
    writeBitmapTile(out, TILE_ICO_NOTE, ICO_NOTE, 3, 0);
    writeBitmapTile(out, TILE_INV_PLAY, ICO_PLAY, 0, 3);
    writeBitmapTile(out, TILE_INV_PAUSE, ICO_PAUSE, 0, 3);
    writeBitmapTile(out, TILE_INV_BACK, ICO_BACK, 0, 3);
    writeBitmapTile(out, TILE_INV_NOTE, ICO_NOTE, 0, 3);
    writeBitmapTile(out, TILE_INV_CHEV, ICO_CHEV, 0, 3);

    // Scrollbar track & thumb on column 19
    writeTilePixels(out, TILE_SCR_RAIL, (x, _y) => (x === 4 || x === 5 ? 1 : 0));
    writeTilePixels(out, TILE_SCR_THUMB, (x, _y) => (x >= 3 && x <= 6 ? 3 : 0));

    // 5. Segmented Spectrum Analyzer Tiles (64 = dim slot grid, 65..71 = smooth 1..7 px bottom-up fill!)
    // Two crisp 3px LED segments per 8px tile (y=1..3 upper bar, y=5..7 lower bar) for authentic hi-fi feel!
    for (let lvl = 0; lvl < 8; lvl++) {
      writeTilePixels(out, TILE_EQ_BASE + lvl, (x, y) => {
        if (x === 0 || x === 7) return 0; // clean 2px gap between neighboring channel bars
        const isSeg = (y >= 1 && y <= 3) || (y >= 5 && y <= 7);
        if (!isSeg) return 0;
        const fromBottom = 7 - y; // 0..7
        if (lvl === 0) return 1; // subtle inactive LED slot
        if (fromBottom < lvl) return 3; // lit dark ink segment
        return 1; // dim unlit slot
      });
    }

    return out;
  }

  function encodeTiles(str, width, inverted = false) {
    const out = new Uint8Array(width);
    const off = inverted ? INV_OFFSET : 0;
    out.fill(off);
    const up = String(str || '').toUpperCase().slice(0, width);
    for (let i = 0; i < up.length; i++) {
      const idx = ALPHABET.indexOf(up[i]);
      out[i] = (idx > 0 ? idx : 0) + off;
    }
    return out;
  }

  function formatDurationTiles(sec) {
    const s = Math.max(0, Math.round(sec || 0));
    const m = Math.min(9, Math.floor(s / 60));
    const r = s % 60;
    return encodeTiles(`${m}:${String(r).padStart(2, '0')}`, 4, false);
  }

  // Compact LR35902 assembler (strictly opcodes supported by real DMG/GBC/Pocket + binjgb + gb-cpu.js!)
  function Asm(org) {
    this.org = org;
    this.b = [];
    this.labels = {};
    this.fix = [];
  }
  Asm.prototype = {
    byte(v) { this.b.push(v & 0xFF); return this; },
    word(v) { return this.byte(v).byte(v >> 8); },
    label(n) { this.labels[n] = this.org + this.b.length; return this; },
    di() { return this.byte(0xF3); },
    ei() { return this.byte(0xFB); },
    ret() { return this.byte(0xC9); },
    reti() { return this.byte(0xD9); },
    nop() { return this.byte(0x00); },
    or_a() { return this.byte(0xB7); },
    xor_a() { return this.byte(0xAF); },
    inc_a() { return this.byte(0x3C); },
    dec_a() { return this.byte(0x3D); },
    inc_b() { return this.byte(0x04); },
    dec_b() { return this.byte(0x05); },
    inc_c() { return this.byte(0x0C); },
    dec_c() { return this.byte(0x0D); },
    inc_d() { return this.byte(0x14); },
    dec_d() { return this.byte(0x15); },
    inc_e() { return this.byte(0x1C); },
    dec_e() { return this.byte(0x1D); },
    inc_de() { return this.byte(0x13); },
    inc_hl() { return this.byte(0x23); },
    add_hl_de() { return this.byte(0x19); },
    add_a_n(n) { return this.byte(0xC6).byte(n); },
    push_hl() { return this.byte(0xE5); },
    pop_hl() { return this.byte(0xE1); },
    push_de() { return this.byte(0xD5); },
    pop_de() { return this.byte(0xD1); },
    push_bc() { return this.byte(0xC5); },
    pop_bc() { return this.byte(0xC1); },
    ld_a_n(n) { return this.byte(0x3E).byte(n); },
    ld_b_n(n) { return this.byte(0x06).byte(n); },
    ld_c_n(n) { return this.byte(0x0E).byte(n); },
    ld_d_n(n) { return this.byte(0x16).byte(n); },
    ld_e_n(n) { return this.byte(0x1E).byte(n); },
    ld_a_b() { return this.byte(0x78); },
    ld_a_c() { return this.byte(0x79); },
    ld_a_d() { return this.byte(0x7A); },
    ld_a_e() { return this.byte(0x7B); },
    ld_b_a() { return this.byte(0x47); },
    ld_c_a() { return this.byte(0x4F); },
    ld_d_a() { return this.byte(0x57); },
    ld_e_a() { return this.byte(0x5F); },
    ld_l_a() { return this.byte(0x6F); },
    ld_h_a() { return this.byte(0x67); },
    ld_a_l() { return this.byte(0x7D); },
    ld_a_h() { return this.byte(0x7C); },
    ld_a_hli() { return this.byte(0x2A); },
    ld_hli_a() { return this.byte(0x22); },
    ld_a_de() { return this.byte(0x1A); },
    ld_sp_nn(nn) { return this.byte(0x31).word(nn); },
    ld_hl_nn(nn) { return this.byte(0x21).word(nn); },
    ld_de_nn(nn) { return this.byte(0x11).word(nn); },
    ld_nn_a(nn) { return this.byte(0xEA).word(nn); },
    ldh_n_a(n) { return this.byte(0xE0).byte(n); },
    ldh_a_n(n) { return this.byte(0xF0).byte(n); },
    ldh_c_a() { return this.byte(0xE2); },
    cp_n(n) { return this.byte(0xFE).byte(n); },
    cp_b() { return this.byte(0xB8); },
    cp_c() { return this.byte(0xB9); },
    and_n(n) { return this.byte(0xE6).byte(n); },
    sub_n(n) { return this.byte(0xD6).byte(n); },
    _jr(op, lbl) { this.byte(op); this.fix.push({ at: this.b.length, lbl, rel: true }); return this.byte(0); },
    jr(l) { return this._jr(0x18, l); },
    jr_z(l) { return this._jr(0x28, l); },
    jr_nz(l) { return this._jr(0x20, l); },
    jr_c(l) { return this._jr(0x38, l); },
    jr_nc(l) { return this._jr(0x30, l); },
    _jp(op, lbl) { this.byte(op); this.fix.push({ at: this.b.length, lbl, rel: false }); return this.word(0); },
    jp(l) { return this._jp(0xC3, l); },
    jp_z(l) { return this._jp(0xCA, l); },
    jp_nz(l) { return this._jp(0xC2, l); },
    call(l) { return this._jp(0xCD, l); },
    finish() {
      for (const f of this.fix) {
        const tgt = this.labels[f.lbl];
        if (tgt == null) throw new Error('Unknown label: ' + f.lbl);
        if (f.rel) {
          const d = tgt - (this.org + f.at + 1);
          if (d < -128 || d > 127) throw new Error(`Branch ${f.lbl} out of range (${d})`);
          this.b[f.at] = d & 0xFF;
        } else {
          this.b[f.at] = tgt & 0xFF;
          this.b[f.at + 1] = (tgt >> 8) & 0xFF;
        }
      }
      return new Uint8Array(this.b);
    },
  };

  function encodeApuStream(events, maxFrames) {
    if (!events || !events.length) {
      const s = new Uint8Array([0xFF]);
      s.totalFrames = 60;
      return s;
    }
    const t0 = events[0].tCycle || 0;
    const byFrame = new Map();
    let lastFrame = 0;

    for (let i = 0; i < events.length; i++) {
      const ev = events[i];
      const f = Math.max(0, Math.floor((ev.tCycle - t0) / FRAME_T_CYCLES));
      if (maxFrames && f >= maxFrames) break;
      if (f > lastFrame) lastFrame = f;
      let list = byFrame.get(f);
      if (!list) {
        list = [];
        byFrame.set(f, list);
      }
      list.push(ev);
    }

    const out = [];
    const curWave = new Uint8Array(16);
    const pendingWave = new Uint8Array(16);
    let waveInit = false;
    let emptyRun = 0;

    const flushEmpty = () => {
      while (emptyRun > 0) {
        const n = Math.min(15, emptyRun);
        out.push(n);
        emptyRun -= n;
      }
    };

    for (let f = 0; f <= lastFrame; f++) {
      const list = byFrame.get(f);
      if (!list || !list.length) {
        emptyRun++;
        continue;
      }

      let waveDirty = false;
      pendingWave.set(curWave);
      const regWrites = [];

      for (const ev of list) {
        const r = ev.reg & 0xFF;
        const v = ev.val & 0xFF;
        if (r >= 0x30 && r <= 0x3F) {
          pendingWave[r - 0x30] = v;
          waveDirty = true;
        } else if (r >= 0x10 && r <= 0x25) {
          if (r === 0x1A && v === 0 && waveDirty) continue;
          regWrites.push([r, v]);
        }
      }

      if (waveDirty && waveInit) {
        let same = true;
        for (let k = 0; k < 16; k++) {
          if (pendingWave[k] !== curWave[k]) { same = false; break; }
        }
        if (same) waveDirty = false;
      }

      if (!waveDirty && !regWrites.length) {
        emptyRun++;
        continue;
      }

      flushEmpty();

      if (waveDirty) {
        out.push(0x30);
        for (let k = 0; k < 16; k++) {
          curWave[k] = pendingWave[k];
          out.push(curWave[k]);
        }
        waveInit = true;
      }

      for (let i = 0; i < regWrites.length; i++) {
        const [r, v] = regWrites[i];
        const isTrigger = (r === 0x14 || r === 0x19 || r === 0x1E || r === 0x23) && (v & 0x80);
        if (!isTrigger && i + 1 < regWrites.length && regWrites[i + 1][0] === r) continue;
        out.push(r, v);
      }

      out.push(0x01);
    }

    flushEmpty();
    out.push(0xFF);
    const arr = new Uint8Array(out);
    arr.totalFrames = Math.max(18, lastFrame + 1);
    return arr;
  }

  function checksum(rom) {
    let h = 0;
    for (let i = 0x134; i <= 0x14C; i++) h = (h - rom[i] - 1) & 0xFF;
    rom[0x14D] = h;
    let g = 0;
    for (let i = 0; i < rom.length; i++) if (i !== 0x14E && i !== 0x14F) g = (g + rom[i]) & 0xFFFF;
    rom[0x14E] = g >> 8;
    rom[0x14F] = g & 0xFF;
    return rom;
  }

  function buildCartridge(tracks, opts = {}) {
    if (!Array.isArray(tracks) || !tracks.length) throw new Error('Need at least 1 track.');
    const list = tracks.slice(0, MAX_TRACKS);
    const N = list.length;
    const VISIBLE_ROWS = Math.min(14, N);
    const pocket = !!opts.pocket;
    const LCDC_REG = pocket ? 0x4E : 0x40;
    const LCD_ON = pocket ? 0x89 : 0x91;

    // 1. Pack each track's bytecode stream across MBC5 banks 1..127
    const banks = [new Uint8Array(BANK_SIZE)];
    const trackMeta = [];

    let curBankIdx = 1;
    let curBank = new Uint8Array(BANK_SIZE);
    banks.push(curBank);
    let at = 0;

    for (let ti = 0; ti < N; ti++) {
      const tr = list[ti];
      const stream = encodeApuStream(tr.events, tr.maxFrames);
      if (at > BANK_SIZE - 64) {
        curBankIdx++;
        if (curBankIdx >= MAX_BANKS) throw new Error('Album exceeds 2 MiB cartridge limit.');
        curBank = new Uint8Array(BANK_SIZE);
        banks.push(curBank);
        at = 0;
      }
      const startBank = curBankIdx;
      const startAddr = 0x4000 + at;

      let p = 0;
      while (p < stream.length) {
        const op = stream[p];
        const sz = op === 0x30 ? 17 : (op >= 0x10 && op <= 0x25) ? 2 : 1;
        if (at + sz > BANK_SIZE - 4) {
          curBankIdx++;
          if (curBankIdx >= MAX_BANKS) throw new Error('Album exceeds 2 MiB cartridge limit.');
          curBank[at++] = 0xFE;
          curBank[at++] = curBankIdx;
          curBank = new Uint8Array(BANK_SIZE);
          banks.push(curBank);
          at = 0;
        }
        for (let k = 0; k < sz && p < stream.length; k++) curBank[at++] = stream[p++];
      }

      const numStr = `${String(ti + 1).padStart(2, '0')}/${String(N).padStart(2, '0')}`;
      const totalSec = Math.max(1, Math.round((stream.totalFrames || 1800) / 59.7275));
      const framesPerStep = Math.max(1, Math.min(255, Math.round((stream.totalFrames || 1800) / 16)));
      trackMeta.push({
        bank: startBank,
        addr: startAddr,
        framesPerStep,
        titleTiles: encodeTiles(tr.title || `TRACK ${ti + 1}`, 18, false),
        numInvTiles: encodeTiles(numStr, 5, true),
        durTiles: formatDurationTiles(totalSec),
      });
    }

    // 2. Bank 0 Memory Map:
    //   $0040: VBlank ISR (reti)
    //   $0100: Entry + Header
    //   $0150..$17FF: LR35902 iPod / Pocket Spotify Driver
    //   $1800..$1FFF: 128 Pixel-Art 2bpp Tiles (2048 bytes -> VRAM $8000..$87FF)
    //   $2000..$21FF: Static UI strings
    //   $2200..$25FF: Track table (up to 32 entries x 32 bytes)
    const TILES_ADDR      = 0x1800;
    const LBL_HEADER_INV  = 0x2000; // 12B inverted mixtape header
    const LBL_CH          = 0x2020; // 16B "P1  P2  WV  NO  "
    const LBL_FOOT_PLAY   = 0x2040; // 20B inverted " A:PLAY B:LIST  DIM "
    const LBL_FOOT_LIST   = 0x2060; // 20B inverted " A:PLAY B:NOW  MOVE "
    const LBL_LIST_HDR    = 0x2080; // 12B inverted "TRACKLIST   "
    const LBL_PLAYING     = 0x20A0; // 8B  "PLAYING "
    const LBL_PAUSED      = 0x20A8; // 8B  "PAUSED  "
    const TABLE_ADDR      = 0x2200; // 32B/entry: bank(1), addr(2), pstep(1), title(18), numInv(5), dur(4), pad(1)

    // HRAM variables ($FF80..$FF9F)
    const H_TRACK   = 0x80; // current playing track 0..N-1
    const H_BANK    = 0x81; // current MBC5 ROM bank
    const H_PTRLO   = 0x82; // stream ptr low
    const H_PTRHI   = 0x83; // stream ptr high
    const H_WAIT    = 0x84; // VBlank wait counter
    const H_PAUSE   = 0x85; // 0=play, 1=pause
    const H_HELD    = 0x86; // debounce flag
    const H_DIM     = 0x87; // 0=normal, 1=dim
    const H_VOL     = 0x88; // 4 bytes ($88..$8B): smooth VU heights 0..28!
    const H_MODE    = 0x8C; // 0=Now Playing, 1=Tracklist
    const H_CURSOR  = 0x8D; // selected track in tracklist
    const H_SCROLL  = 0x8E; // top visible track in tracklist
    const H_PROG    = 0x8F; // progress bar position 0..15 (16 inner tiles)
    const H_PSTEP   = 0x90; // frames per progress step
    const H_PCNT    = 0x91; // frame countdown for progress step
    const H_DIRTY   = 0x92; // 1=full redraw on next VBlank
    const H_ROWIDX  = 0x93; // scratch: playlist row track index
    const H_ROWCNT  = 0x94; // scratch: playlist remaining rows
    const H_FRMS    = 0x95; // 0..59 frame sub-second counter
    const H_SECS    = 0x96; // 0..59 elapsed seconds
    const H_MINS    = 0x97; // 0..9 elapsed minutes
    const H_TIMEDIR = 0x98; // 1=update elapsed timer + progress bar in VBlank
    const H_SCRROW  = 0x99; // scrollbar thumb row 0..VISIBLE_ROWS-1

    const drv = new Asm(0x0150);
    drv.di().ld_sp_nn(0xFFFE);
    drv.xor_a()
      .ldh_n_a(H_TRACK)
      .ldh_n_a(H_PAUSE)
      .ldh_n_a(H_HELD)
      .ldh_n_a(H_DIM)
      .ldh_n_a(H_MODE)
      .ldh_n_a(H_CURSOR)
      .ldh_n_a(H_SCROLL)
      .ldh_n_a(H_DIRTY);
    drv.ld_a_n(0x01).ldh_n_a(0xFF); // IE = VBlank

    // Upload 128 custom pixel-art tiles (8 x 256 = 2048 bytes) to VRAM $8000 once at boot
    drv.label('bootWaitVbl').ldh_a_n(0x44).cp_n(144).jr_c('bootWaitVbl');
    drv.xor_a().ldh_n_a(LCDC_REG);
    drv.ld_de_nn(TILES_ADDR).ld_hl_nn(0x8000).ld_c_n(8);
    drv.label('tileBank').ld_b_n(0);
    drv.label('tileLoop').ld_a_de().ld_hli_a().inc_de().dec_b().jr_nz('tileLoop');
    drv.dec_c().jr_nz('tileBank');
    drv.ld_a_n(0xE4).ldh_n_a(0x47);
    drv.xor_a().ldh_n_a(0x42).ldh_n_a(0x43).ldh_n_a(0x0F);
    drv.ld_a_n(LCD_ON).ldh_n_a(LCDC_REG);

    // ---- Load Track H_TRACK
    drv.label('loadTrack');
    drv.di();
    drv.xor_a().ldh_n_a(0x26);
    drv.ld_a_n(0x80).ldh_n_a(0x26);
    drv.ld_a_n(0x77).ldh_n_a(0x24);
    drv.ld_a_n(0xFF).ldh_n_a(0x25);
    drv.xor_a()
      .ldh_n_a(H_VOL)
      .ldh_n_a(H_VOL + 1)
      .ldh_n_a(H_VOL + 2)
      .ldh_n_a(H_VOL + 3)
      .ldh_n_a(H_PROG)
      .ldh_n_a(H_PAUSE)
      .ldh_n_a(H_FRMS)
      .ldh_n_a(H_SECS)
      .ldh_n_a(H_MINS)
      .ldh_n_a(H_TIMEDIR);
    drv.ld_a_n(1).ldh_n_a(H_WAIT).ldh_n_a(H_DIRTY);

    drv.ldh_a_n(H_TRACK).call('trackEntryPtr');
    drv.ld_a_hli().ldh_n_a(H_BANK).ld_nn_a(0x2000);
    drv.ld_a_hli().ldh_n_a(H_PTRLO);
    drv.ld_a_hli().ldh_n_a(H_PTRHI);
    drv.ld_a_hli().ldh_n_a(H_PSTEP).ldh_n_a(H_PCNT);
    drv.ei();

    // ---- Main VBlank Frame Loop
    drv.label('frameLoop');
    drv.label('waitNotVbl').ldh_a_n(0x44).cp_n(144).jr_nc('waitNotVbl');
    drv.label('waitVbl').ldh_a_n(0x44).cp_n(144).jr_c('waitVbl');

    drv.ldh_a_n(H_DIRTY).or_a().jr_z('skipFullDraw');
    drv.xor_a().ldh_n_a(H_DIRTY);
    drv.call('redrawScreen');
    drv.jp('afterVisuals');

    drv.label('skipFullDraw');
    drv.ldh_a_n(H_MODE).or_a().jp_nz('afterVisuals');

    // Smooth 28-step vertical segmented EQ decay (decay by 1 per frame, 4 stacked tiles x 7 levels!)
    for (let ch = 0; ch < 4; ch++) {
      drv.ldh_a_n(H_VOL + ch).or_a().jr_z(`decSkip${ch}`).dec_a().ldh_n_a(H_VOL + ch);
      drv.label(`decSkip${ch}`);
    }
    const eqCols = [3, 7, 11, 15]; // 4 bars, each 2 tiles wide centered inside the framed card!
    for (let ch = 0; ch < 4; ch++) {
      // Rows 6, 5, 4, 3 (bottom tier=0 to top tier=3), each tier spans 7 levels (0..7)
      for (let tier = 0; tier < 4; tier++) {
        const baseLvl = tier * 7;
        const vramAddr = 0x9800 + (6 - tier) * 32 + eqCols[ch];
        drv.ldh_a_n(H_VOL + ch);
        if (baseLvl > 0) {
          drv.cp_n(baseLvl).jr_nc(`eqSub_${ch}_${tier}`);
          drv.xor_a().jr(`eqTile_${ch}_${tier}`);
          drv.label(`eqSub_${ch}_${tier}`).sub_n(baseLvl);
        }
        drv.cp_n(7).jr_c(`eqTile_${ch}_${tier}`).ld_a_n(7);
        drv.label(`eqTile_${ch}_${tier}`).add_a_n(TILE_EQ_BASE);
        drv.ld_hl_nn(vramAddr).ld_hli_a().ld_hli_a();
      }
    }

    // Update live elapsed M:SS clock & iPod progress bar when unpaused!
    drv.ldh_a_n(H_PAUSE).or_a().jp_nz('afterVisuals');

    // Elapsed clock (60 frames -> +1 second)
    drv.ldh_a_n(H_FRMS).inc_a().cp_n(60).jr_c('saveFrms');
    drv.xor_a().ldh_n_a(H_FRMS);
    drv.ldh_a_n(H_SECS).inc_a().cp_n(60).jr_c('saveSecs');
    drv.xor_a().ldh_n_a(H_SECS);
    drv.ldh_a_n(H_MINS).inc_a().cp_n(10).jr_c('saveMins').ld_a_n(9);
    drv.label('saveMins').ldh_n_a(H_MINS);
    drv.jr('drawElapsedClock');
    drv.label('saveSecs').ldh_n_a(H_SECS);
    drv.label('drawElapsedClock');
    drv.call('writeElapsedClock');
    drv.jr('tickProg');
    drv.label('saveFrms').ldh_n_a(H_FRMS);

    // Advance 16-tile iPod pill progress scrubber on Row 13 ($99A2..$99B1)
    drv.label('tickProg');
    drv.ldh_a_n(H_PCNT).dec_a().ldh_n_a(H_PCNT).jr_nz('afterVisuals');
    drv.ldh_a_n(H_PSTEP).ldh_n_a(H_PCNT);
    drv.ldh_a_n(H_PROG).cp_n(15).jr_nc('afterVisuals');
    drv.inc_a().ldh_n_a(H_PROG);
    drv.call('drawProgressBar');

    drv.label('afterVisuals');
    // ---- Read Joypad (active-low $0F = none pressed)
    drv.ld_a_n(0x20).ldh_n_a(0x00).ldh_a_n(0x00).ldh_a_n(0x00).and_n(0x0F).ld_b_a(); // B = dpad
    drv.ld_a_n(0x10).ldh_n_a(0x00).ldh_a_n(0x00).ldh_a_n(0x00).and_n(0x0F).ld_c_a(); // C = buttons
    drv.ld_a_b().cp_n(0x0F).jr_nz('someKey');
    drv.ld_a_c().cp_n(0x0F).jr_nz('someKey');
    drv.xor_a().ldh_n_a(H_HELD).jp('chkPausedState');

    drv.label('someKey');
    drv.ldh_a_n(H_HELD).or_a().jp_nz('chkPausedState');
    drv.ld_a_n(1).ldh_n_a(H_HELD);

    // Select (C bit 2 == 0) -> Pocket Dim toggle
    drv.ld_a_c().and_n(0x04).jr_nz('chkBtnB');
    drv.ldh_a_n(H_DIM).or_a().jr_nz('undim');
    drv.ld_a_n(1).ldh_n_a(H_DIM).ld_a_n(0xFF).ldh_n_a(0x47).jp('chkPausedState');
    drv.label('undim');
    drv.xor_a().ldh_n_a(H_DIM).ld_a_n(0xE4).ldh_n_a(0x47).jp('chkPausedState');

    // B (C bit 1 == 0) -> Toggle Now Playing (0) <-> Tracklist (1) with zero audio dropout!
    drv.label('chkBtnB');
    drv.ld_a_c().and_n(0x02).jr_nz('chkRight');
    drv.ldh_a_n(H_MODE).or_a().jr_nz('goNowPlaying');
    drv.ld_a_n(1).ldh_n_a(H_MODE).ldh_n_a(H_DIRTY);
    drv.ldh_a_n(H_TRACK).ldh_n_a(H_CURSOR);
    drv.call('clampScroll');
    drv.jp('chkPausedState');
    drv.label('goNowPlaying');
    drv.xor_a().ldh_n_a(H_MODE);
    drv.ld_a_n(1).ldh_n_a(H_DIRTY).jp('chkPausedState');

    // Right -> Next track
    drv.label('chkRight');
    drv.ld_a_b().and_n(0x01).jr_nz('chkLeft');
    drv.ldh_a_n(H_TRACK).inc_a().cp_n(N).jr_c('setTrkR').xor_a();
    drv.label('setTrkR').ldh_n_a(H_TRACK).ldh_n_a(H_CURSOR).call('clampScroll').jp('loadTrack');

    // Left -> Prev track
    drv.label('chkLeft');
    drv.ld_a_b().and_n(0x02).jr_nz('chkUp');
    drv.ldh_a_n(H_TRACK).or_a().jr_nz('decTrkL').ld_a_n(N);
    drv.label('decTrkL').dec_a().ldh_n_a(H_TRACK).ldh_n_a(H_CURSOR).call('clampScroll').jp('loadTrack');

    // Up -> Scroll tracklist cursor up
    drv.label('chkUp');
    drv.ld_a_b().and_n(0x04).jr_nz('chkDown');
    drv.ldh_a_n(H_MODE).or_a().jp_z('chkBtnA');
    drv.ldh_a_n(H_CURSOR).or_a().jr_nz('decCur').ld_a_n(N);
    drv.label('decCur').dec_a().ldh_n_a(H_CURSOR);
    drv.call('clampScroll');
    drv.ld_a_n(1).ldh_n_a(H_DIRTY).jp('chkPausedState');

    // Down -> Scroll tracklist cursor down
    drv.label('chkDown');
    drv.ld_a_b().and_n(0x08).jr_nz('chkBtnA');
    drv.ldh_a_n(H_MODE).or_a().jp_z('chkBtnA');
    drv.ldh_a_n(H_CURSOR).inc_a().cp_n(N).jr_c('setCurD').xor_a();
    drv.label('setCurD').ldh_n_a(H_CURSOR);
    drv.call('clampScroll');
    drv.ld_a_n(1).ldh_n_a(H_DIRTY).jp('chkPausedState');

    // A / Start -> Pick highlighted track in Tracklist, or Play/Pause in Now Playing
    drv.label('chkBtnA');
    drv.ld_a_c().and_n(0x09).cp_n(0x09).jp_z('chkPausedState');
    drv.ldh_a_n(H_MODE).or_a().jr_z('togglePause');
    drv.ldh_a_n(H_CURSOR).ldh_n_a(H_TRACK);
    drv.xor_a().ldh_n_a(H_MODE);
    drv.jp('loadTrack');

    drv.label('togglePause');
    drv.ldh_a_n(H_PAUSE).or_a().jr_nz('unpause');
    drv.ld_a_n(1).ldh_n_a(H_PAUSE).ldh_n_a(H_DIRTY);
    drv.xor_a().ldh_n_a(0x24).jp('frameLoop');
    drv.label('unpause');
    drv.xor_a().ldh_n_a(H_PAUSE);
    drv.ld_a_n(1).ldh_n_a(H_DIRTY);
    drv.ld_a_n(0x77).ldh_n_a(0x24);

    drv.label('chkPausedState');
    drv.ldh_a_n(H_PAUSE).or_a().jr_z('runAudio').jp('frameLoop');

    // ---- Step APU Bytecode Stream!
    drv.label('runAudio');
    drv.ldh_a_n(H_WAIT).dec_a().ldh_n_a(H_WAIT).jr_z('doStream').jp('frameLoop');

    drv.label('doStream');
    drv.ldh_a_n(H_BANK).ld_nn_a(0x2000);
    drv.ldh_a_n(H_PTRLO).ld_l_a().ldh_a_n(H_PTRHI).ld_h_a();

    drv.label('streamLoop');
    drv.ld_a_hli();
    drv.cp_n(0xFF).jr_nz('notEof');
    drv.ldh_a_n(H_TRACK).inc_a().cp_n(N).jr_c('eofNext').xor_a();
    drv.label('eofNext').ldh_n_a(H_TRACK).ldh_n_a(H_CURSOR).call('clampScroll').jp('loadTrack');

    drv.label('notEof');
    drv.cp_n(0xFE).jr_nz('notBank');
    drv.ld_a_hli().ldh_n_a(H_BANK).ld_nn_a(0x2000);
    drv.ld_hl_nn(0x4000).jr('streamLoop');

    drv.label('notBank');
    drv.cp_n(0x10).jr_nc('notWait');
    drv.ldh_n_a(H_WAIT);
    drv.ld_a_l().ldh_n_a(H_PTRLO).ld_a_h().ldh_n_a(H_PTRHI);
    drv.jp('frameLoop');

    drv.label('notWait');
    drv.cp_n(0x30).jr_nz('regWrite');
    drv.xor_a().ldh_n_a(0x1A);
    drv.ld_c_n(0x30).ld_b_n(16);
    drv.label('wavLoop').ld_a_hli().ldh_c_a().inc_c().dec_b().jr_nz('wavLoop');
    drv.ld_a_n(0x80).ldh_n_a(0x1A);
    drv.ld_a_n(24).ldh_n_a(H_VOL + 2);
    drv.jr('streamLoop');

    drv.label('regWrite');
    drv.ld_c_a().ld_a_hli().ldh_c_a();
    drv.and_n(0x80).jr_z('streamLoop');
    drv.ld_a_c();
    drv.cp_n(0x14).jr_nz('vu2').ld_a_n(27).ldh_n_a(H_VOL).jr('streamLoop');
    drv.label('vu2').cp_n(0x19).jr_nz('vu3').ld_a_n(25).ldh_n_a(H_VOL + 1).jr('streamLoop');
    drv.label('vu3').cp_n(0x1E).jr_nz('vu4').ld_a_n(26).ldh_n_a(H_VOL + 2).jr('streamLoop');
    drv.label('vu4').cp_n(0x23).jr_nz('streamLoop').ld_a_n(24).ldh_n_a(H_VOL + 3).jr('streamLoop');

    // ==================== Subroutines ====================

    // trackEntryPtr: A = trackIdx -> HL = TABLE_ADDR + A * 32
    drv.label('trackEntryPtr');
    drv.ld_e_a().ld_d_n(0).ld_hl_nn(0).ld_b_n(32);
    drv.label('mul32Loop').add_hl_de().dec_b().jr_nz('mul32Loop');
    drv.ld_de_nn(TABLE_ADDR).add_hl_de().ret();

    // copyBytes: DE = src, HL = dst, B = count
    drv.label('copyBytes');
    drv.ld_a_de().ld_hli_a().inc_de().dec_b().jr_nz('copyBytes').ret();

    // copyBytesInv: DE = src (normal tiles), HL = dst, B = count -> writes (tile + INV_OFFSET)!
    drv.label('copyBytesInv');
    drv.ld_a_de().add_a_n(INV_OFFSET).ld_hli_a().inc_de().dec_b().jr_nz('copyBytesInv').ret();

    // writeElapsedClock: writes M:SS at Row 14, Col 1 ($99C1..$99C4)
    drv.label('writeElapsedClock');
    drv.ld_hl_nn(0x99C1);
    drv.ldh_a_n(H_MINS).add_a_n(TILE_DIGIT0).ld_hli_a();
    drv.ld_a_n(TILE_COLON).ld_hli_a();
    // Divide H_SECS by 10 via repeated subtraction (0..5 tens)
    drv.ldh_a_n(H_SECS).ld_b_n(0);
    drv.label('div10Loop').cp_n(10).jr_c('div10Done').sub_n(10).inc_b().jr('div10Loop');
    drv.label('div10Done').ld_c_a(); // C = ones, B = tens
    drv.ld_a_b().add_a_n(TILE_DIGIT0).ld_hli_a();
    drv.ld_a_c().add_a_n(TILE_DIGIT0).ld_hli_a();
    drv.ret();

    // drawProgressBar: draws Row 13 ($99A1..$99B2): LCAP + 16 inner tiles (filled / head / rail) + RCAP
    drv.label('drawProgressBar');
    drv.ld_hl_nn(0x99A1);
    drv.ld_a_n(TILE_PROG_LCAP).ld_hli_a();
    drv.ldh_a_n(H_PROG).ld_c_a();
    drv.ld_b_n(0);
    drv.label('pbLoop');
    drv.ld_a_b().cp_c().jr_z('pbHead').jr_nc('pbRail');
    drv.ld_a_n(TILE_PROG_FILL).jr('pbWr');
    drv.label('pbHead').ld_a_n(TILE_PROG_HEAD).jr('pbWr');
    drv.label('pbRail').ld_a_n(TILE_PROG_RAIL);
    drv.label('pbWr').ld_hli_a().inc_b().ld_a_b().cp_n(16).jr_nz('pbLoop');
    drv.ld_a_n(TILE_PROG_RCAP).ld_hli_a();
    drv.ret();

    // clampScroll: keeps H_CURSOR inside [H_SCROLL .. H_SCROLL + VISIBLE_ROWS - 1]
    drv.label('clampScroll');
    drv.ldh_a_n(H_CURSOR).ld_b_a();
    drv.ldh_a_n(H_SCROLL);
    drv.cp_b().jr_c('chkScrollHi').jr_z('chkScrollHi');
    drv.ld_a_b().ldh_n_a(H_SCROLL).ret();
    drv.label('chkScrollHi');
    drv.add_a_n(VISIBLE_ROWS);
    drv.cp_b().jr_z('adjScrollDown').jr_nc('scrollOk');
    drv.label('adjScrollDown');
    drv.ld_a_b().sub_n(VISIBLE_ROWS - 1).ldh_n_a(H_SCROLL);
    drv.label('scrollOk').ret();

    // redrawScreen: redraws full 20x18 tilemap cleanly during VBlank
    drv.label('redrawScreen');
    drv.xor_a().ldh_n_a(LCDC_REG);
    drv.ld_hl_nn(0x9800).ld_c_n(3).xor_a();
    drv.label('clrB').ld_b_n(0);
    drv.label('clrL').ld_hli_a().dec_b().jr_nz('clrL');
    drv.dec_c().jr_nz('clrB');

    // Row 0: Full-width INVERTED dark iPod header bar ($9800..$9813)
    drv.ld_hl_nn(0x9800).ld_b_n(20).ld_a_n(TILE_INV_SPACE);
    drv.label('hdrFill').ld_hli_a().dec_b().jr_nz('hdrFill');
    // Row 1: Crisp 1px drop-shadow rule under header ($9820..$9833)
    drv.ld_hl_nn(0x9820).ld_b_n(20).ld_a_n(TILE_HDR_RULE);
    drv.label('ruleFill').ld_hli_a().dec_b().jr_nz('ruleFill');

    drv.ldh_a_n(H_MODE).or_a().jp_nz('drawPlaylist');

    // ================= SCREEN 0: ERA-NATIVE IPOD NOW PLAYING =================
    // Row 0 Left: Inverted Play/Pause icon ($9800) + Mixtape Name ($9802..$980D)
    drv.ldh_a_n(H_PAUSE).or_a().jr_nz('hdrPauseIco');
    drv.ld_a_n(TILE_INV_PLAY).jr('hdrWrIco');
    drv.label('hdrPauseIco').ld_a_n(TILE_INV_PAUSE);
    drv.label('hdrWrIco').ld_hl_nn(0x9800).ld_hli_a();
    drv.ld_de_nn(LBL_HEADER_INV).ld_hl_nn(0x9802).ld_b_n(12).call('copyBytes');

    // Row 0 Right: Track Counter 01/NN (inverted, $980F..$9813)
    drv.ldh_a_n(H_TRACK).call('trackEntryPtr');
    drv.ld_de_nn(22).add_hl_de();
    drv.ld_a_h().ld_d_a().ld_a_l().ld_e_a();
    drv.ld_hl_nn(0x980F).ld_b_n(5).call('copyBytes');

    // Rows 2..8: Rounded-Corner Visualizer Frame (Cols 1..18)
    // Top border Row 2 ($9841..$9852)
    drv.ld_hl_nn(0x9841).ld_a_n(TILE_BOX_TL).ld_hli_a();
    drv.ld_b_n(16).ld_a_n(TILE_BOX_T);
    drv.label('boxTopL').ld_hli_a().dec_b().jr_nz('boxTopL');
    drv.ld_a_n(TILE_BOX_TR).ld_hli_a();

    // Side borders Rows 3..7
    for (let r = 3; r <= 7; r++) {
      drv.ld_hl_nn(0x9800 + r * 32 + 1).ld_a_n(TILE_BOX_L).ld_hli_a();
      drv.ld_hl_nn(0x9800 + r * 32 + 18).ld_a_n(TILE_BOX_R).ld_hli_a();
    }
    // Pre-fill dim EQ slots inside Rows 3..6 so frame looks populated immediately even when paused!
    for (let ch = 0; ch < 4; ch++) {
      for (let r = 3; r <= 6; r++) {
        drv.ld_hl_nn(0x9800 + r * 32 + eqCols[ch]).ld_a_n(TILE_EQ_BASE).ld_hli_a().ld_hli_a();
      }
    }
    // Channel labels inside card on Row 7 ($98E2..$98F1)
    drv.ld_de_nn(LBL_CH).ld_hl_nn(0x98E2).ld_b_n(16).call('copyBytes');

    // Bottom border Row 8 ($9901..$9912)
    drv.ld_hl_nn(0x9901).ld_a_n(TILE_BOX_BL).ld_hli_a();
    drv.ld_b_n(16).ld_a_n(TILE_BOX_B);
    drv.label('boxBotL').ld_hli_a().dec_b().jr_nz('boxBotL');
    drv.ld_a_n(TILE_BOX_BR).ld_hli_a();

    // Row 10: Track Title ($9941..$9952, 18 chars)
    drv.ldh_a_n(H_TRACK).call('trackEntryPtr');
    drv.ld_de_nn(4).add_hl_de();
    drv.ld_a_h().ld_d_a().ld_a_l().ld_e_a();
    drv.ld_hl_nn(0x9941).ld_b_n(18).call('copyBytes');

    // Row 11: Status line (Note icon + PLAYING / PAUSED)
    drv.ld_hl_nn(0x9961).ld_a_n(TILE_ICO_NOTE).ld_hli_a();
    drv.ldh_a_n(H_PAUSE).or_a().jr_nz('lblPaused');
    drv.ld_de_nn(LBL_PLAYING).jr('cpyStatus');
    drv.label('lblPaused').ld_de_nn(LBL_PAUSED);
    drv.label('cpyStatus').ld_hl_nn(0x9963).ld_b_n(8).call('copyBytes');

    // Row 13: iPod Pill Progress Bar
    drv.call('drawProgressBar');

    // Row 14: Elapsed M:SS ($99C1) and Total Duration M:SS ($99CF)
    drv.call('writeElapsedClock');
    drv.ldh_a_n(H_TRACK).call('trackEntryPtr');
    drv.ld_de_nn(27).add_hl_de();
    drv.ld_a_h().ld_d_a().ld_a_l().ld_e_a();
    drv.ld_hl_nn(0x99CF).ld_b_n(4).call('copyBytes');

    // Row 17: Inverted Soft-Key Footer Bar ($9A20..$9A33)
    drv.ld_de_nn(LBL_FOOT_PLAY).ld_hl_nn(0x9A20).ld_b_n(20).call('copyBytes');
    drv.jp('drawDone');

    // ================= SCREEN 1: AUTHENTIC IPOD TRACKLIST =================
    drv.label('drawPlaylist');
    // Row 0: Inverted Back Arrow + TRACKLIST + Cursor 01/NN
    drv.ld_hl_nn(0x9800).ld_a_n(TILE_INV_BACK).ld_hli_a();
    drv.ld_de_nn(LBL_LIST_HDR).ld_hl_nn(0x9802).ld_b_n(12).call('copyBytes');
    drv.ldh_a_n(H_CURSOR).call('trackEntryPtr');
    drv.ld_de_nn(22).add_hl_de();
    drv.ld_a_h().ld_d_a().ld_a_l().ld_e_a();
    drv.ld_hl_nn(0x980F).ld_b_n(5).call('copyBytes');

    // Compute scrollbar thumb row = H_CURSOR - H_SCROLL (always 0..VISIBLE_ROWS-1!)
    drv.ldh_a_n(H_SCROLL).ld_b_a();
    drv.ldh_a_n(H_CURSOR);
    drv.label('scrSubLoop').ld_c_a().ld_a_b().or_a().jr_z('scrSubDone').dec_b().ld_a_c().dec_a().jr('scrSubLoop');
    drv.label('scrSubDone').ld_a_c().ldh_n_a(H_SCRROW);

    drv.ldh_a_n(H_SCROLL).ldh_n_a(H_ROWIDX);
    drv.ld_a_n(VISIBLE_ROWS).ldh_n_a(H_ROWCNT);
    drv.ld_hl_nn(0x9840); // Start at Row 2 (up to 14 rows: Rows 2..15!)

    drv.label('listRowLoop');
    drv.push_hl();
    drv.ldh_a_n(H_ROWIDX).ld_b_a();
    drv.ldh_a_n(H_CURSOR).cp_b().jr_nz('drawNormalRow');

    // Selected Cursor Row: FULL-WIDTH INVERTED DARK IPOD SELECTION BAR!
    drv.ldh_a_n(H_TRACK).cp_b().jr_nz('selNotPlaying');
    drv.ld_a_n(TILE_INV_PLAY).jr('selWrIco');
    drv.label('selNotPlaying').ld_a_n(TILE_INV_CHEV);
    drv.label('selWrIco').ld_hli_a();
    drv.push_hl();
    drv.ldh_a_n(H_ROWIDX).call('trackEntryPtr');
    drv.ld_de_nn(4).add_hl_de();
    drv.ld_a_h().ld_d_a().ld_a_l().ld_e_a();
    drv.pop_hl();
    drv.ld_b_n(18).call('copyBytesInv');
    drv.ld_a_n(TILE_SCR_THUMB).ld_hli_a();
    drv.jr('nextListRow');

    // Normal Unselected Row: light bg + play icon if currently playing + right scrollbar rail
    drv.label('drawNormalRow');
    drv.ldh_a_n(H_TRACK).cp_b().jr_nz('normBlank');
    drv.ld_a_n(TILE_ICO_PLAY).jr('normWrIco');
    drv.label('normBlank').xor_a();
    drv.label('normWrIco').ld_hli_a();
    drv.push_hl();
    drv.ldh_a_n(H_ROWIDX).call('trackEntryPtr');
    drv.ld_de_nn(4).add_hl_de();
    drv.ld_a_h().ld_d_a().ld_a_l().ld_e_a();
    drv.pop_hl();
    drv.ld_b_n(18).call('copyBytes');
    drv.ld_a_n(TILE_SCR_RAIL).ld_hli_a();

    drv.label('nextListRow');
    drv.pop_hl().ld_de_nn(32).add_hl_de();
    drv.ldh_a_n(H_ROWIDX).inc_a().ldh_n_a(H_ROWIDX);
    drv.ldh_a_n(H_ROWCNT).dec_a().ldh_n_a(H_ROWCNT).jp_nz('listRowLoop');

    // Row 17: Inverted Soft-Key Footer Bar ($9A20..$9A33)
    drv.ld_de_nn(LBL_FOOT_LIST).ld_hl_nn(0x9A20).ld_b_n(20).call('copyBytes');

    drv.label('drawDone');
    drv.ldh_a_n(H_DIM).or_a().jr_z('palNorm').ld_a_n(0xFF).jr('wrPal');
    drv.label('palNorm').ld_a_n(0xE4);
    drv.label('wrPal').ldh_n_a(0x47);
    drv.xor_a().ldh_n_a(0x42).ldh_n_a(0x43).ldh_n_a(0x0F);
    drv.ld_a_n(LCD_ON).ldh_n_a(LCDC_REG);
    drv.ret();

    const codeBytes = drv.finish();
    if (0x0150 + codeBytes.length >= TILES_ADDR) {
      throw new Error(`LR35902 iPod driver overflowed TILES_ADDR (${codeBytes.length} bytes)`);
    }

    // 3. Assemble full power-of-two MBC5 ROM image (64 KiB .. 2 MiB)
    const romBanks = Math.max(4, 1 << Math.ceil(Math.log2(banks.length)));
    const rom = new Uint8Array(romBanks * BANK_SIZE);
    banks.forEach((b, idx) => rom.set(b, idx * BANK_SIZE));

    rom[0x0040] = 0xD9; // VBlank ISR: reti
    rom.set([0x00, 0xC3, 0x50, 0x01], 0x0100); // nop; jp $0150
    rom.set(pocket ? POCKET_LOGO : NINTENDO_LOGO, 0x0104);
    const hdrTitle = String(opts.title || 'CHIPTUNES MIX').toUpperCase().replace(/[^A-Z0-9 ]/g, ' ').slice(0, 15);
    for (let i = 0; i < hdrTitle.length; i++) rom[0x0134 + i] = hdrTitle.charCodeAt(i);
    rom[0x0147] = 0x19; // MBC5
    rom[0x0148] = Math.round(Math.log2(romBanks)) - 1;
    rom[0x0149] = 0x00;
    rom[0x014B] = 0x33;

    rom.set(codeBytes, 0x0150);
    rom.set(makeTileset(), TILES_ADDR);

    const bannerRaw = String(opts.dedication || opts.title || 'CHIPTUNES').toUpperCase().slice(0, 12);
    rom.set(encodeTiles(bannerRaw, 12, true), LBL_HEADER_INV);
    rom.set(encodeTiles(' P1  P2  WV  NO ', 16, false), LBL_CH);
    rom.set(encodeTiles(' A:PLAY B:LIST  DIM ', 20, true), LBL_FOOT_PLAY);
    rom.set(encodeTiles(' A:PLAY B:NOW  MOVE ', 20, true), LBL_FOOT_LIST);
    rom.set(encodeTiles('TRACKLIST', 12, true), LBL_LIST_HDR);
    rom.set(encodeTiles('PLAYING ', 8, false), LBL_PLAYING);
    rom.set(encodeTiles('PAUSED  ', 8, false), LBL_PAUSED);

    trackMeta.forEach((m, idx) => {
      const off = TABLE_ADDR + idx * 32;
      rom[off + 0] = m.bank & 0xFF;
      rom[off + 1] = m.addr & 0xFF;
      rom[off + 2] = m.addr >> 8;
      rom[off + 3] = m.framesPerStep & 0xFF;
      rom.set(m.titleTiles, off + 4);      // 18B ($04..$15)
      rom.set(m.numInvTiles, off + 22);    // 5B  ($16..$1A)
      rom.set(m.durTiles, off + 27);       // 4B  ($1B..$1E)
    });

    return checksum(rom);
  }

  const api = { encodeApuStream, buildCartridge };
  G.CT_LSDJ_ROM = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof globalThis !== 'undefined' ? globalThis : this);
