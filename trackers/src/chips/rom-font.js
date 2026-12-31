// Compact 8x8 1bpp Bitmap Font + Hardware Tile Converters for Bootable Interactive Console ROMs
// (src/chips/rom-font.js)
// Generates real PPU/VDP/VIC-II tile graphics for LSDj-NES (.nes), LSDj-MD (.md), and LSDj-SMS (.sms).
// Covers ASCII 0x20..0x5F (space, digits, punctuation, uppercase A-Z) = 64 glyphs.

const GLYPHS_HEX = {
  " ": "0000000000000000",
  "!": "183c3c1818001800",
  '"': "6666240000000000",
  "#": "6c6cfe6cfe6c6c00",
  "$": "183e603c067c1800",
  "%": "00c6cc183066c600",
  "&": "386c3876dccc7600",
  "'": "1818300000000000",
  "(": "0c18303030180c00",
  ")": "30180c0c0c183000",
  "*": "00663cff3c660000",
  "+": "0018187e18180000",
  ",": "0000000000181830",
  "-": "0000007e00000000",
  ".": "0000000000181800",
  "/": "060c183060c08000",
  "0": "3c666e7666663c00",
  "1": "1838181818187e00",
  "2": "3c660c1830667e00",
  "3": "3c66061c06663c00",
  "4": "0c1c3c6cfe0c0c00",
  "5": "7e607c0606663c00",
  "6": "1c30607c66663c00",
  "7": "7e660c1818181800",
  "8": "3c66663c66663c00",
  "9": "3c66663e060c3800",
  ":": "0018180000181800",
  ";": "0018180000181830",
  "<": "0c18306030180c00",
  "=": "00007e007e000000",
  ">": "30180c060c183000",
  "?": "3c660c1818001800",
  "@": "3c666e6e60623c00",
  "A": "183c66667e666600",
  "B": "7c66667c66667c00",
  "C": "3c66606060663c00",
  "D": "786c6666666c7800",
  "E": "7e60607c60607e00",
  "F": "7e60607c60606000",
  "G": "3c66606e66663e00",
  "H": "6666667e66666600",
  "I": "3c18181818183c00",
  "J": "1e0c0c0c6c6c3800",
  "K": "666c7870786c6600",
  "L": "6060606060607e00",
  "M": "c6eefefed6c6c600",
  "N": "66767e7e6e666600",
  "O": "3c66666666663c00",
  "P": "7c66667c60606000",
  "Q": "3c6666666e3c0600",
  "R": "7c66667c6c666600",
  "S": "3c6630180c663c00",
  "T": "7e5a181818183c00",
  "U": "6666666666663c00",
  "V": "66666666663c1800",
  "W": "c6c6c6d6fefee600",
  "X": "66663c183c666600",
  "Y": "66663c1818183c00",
  "Z": "7e060c1830607e00",
  "[": "3c30303030303c00",
  "\\": "c06030180c060200",
  "]": "3c0c0c0c0c0c3c00",
  "^": "183c660000000000",
  "_": "00000000000000ff",
};

/**
 * Return 8 row bytes (1bpp MSB-left) for ASCII code 0x20..0x5F.
 */
export function getGlyph1bpp(asciiCode) {
  const ch = String.fromCharCode(asciiCode >= 0x61 && asciiCode <= 0x7a ? asciiCode - 32 : asciiCode);
  const hex = GLYPHS_HEX[ch] || GLYPHS_HEX[" "];
  const out = new Uint8Array(8);
  for (let r = 0; r < 8; r++) out[r] = parseInt(hex.slice(r * 2, r * 2 + 2), 16) || 0;
  return out;
}

/**
 * Build an 8 KiB NES CHR-ROM bank with ASCII 0x20..0x5F mapped to tiles 0x20..0x5F
 * (so ASCII character codes can be written directly to PPU nametable $2000!).
 * Bitplane 0 carries the crisp foreground glyph; bitplane 1 is 0 (color index 1).
 * Tiles 0x00..0x0F also include a solid highlight block (tile 0x01) and playhead cursor (0x02).
 */
export function buildNesChrFont8k() {
  const chr = new Uint8Array(8192);
  // Tile 0x01: solid bar (color 1), Tile 0x02: right arrow cursor '>'
  for (let r = 0; r < 8; r++) chr[16 + r] = 0xff;
  chr[32 + 1] = 0x30; chr[32 + 2] = 0x38; chr[32 + 3] = 0x3c; chr[32 + 4] = 0x38; chr[32 + 5] = 0x30;
  for (let code = 0x20; code <= 0x5f; code++) {
    const rows = getGlyph1bpp(code);
    const base = code * 16;
    for (let r = 0; r < 8; r++) {
      chr[base + r] = rows[r];
      chr[base + 8 + r] = 0;
    }
  }
  return chr;
}

/**
 * Build 64 Sega Genesis VDP 4bpp tiles (32 bytes/tile = 2048 bytes) for ASCII 0x20..0x5F.
 * Stored as tile index (code - 0x20), with foreground pixel color index 1 (or `fgIdx`).
 */
export function buildGenesisVdpFont4bpp(fgIdx = 1) {
  const out = new Uint8Array(64 * 32);
  const fg = fgIdx & 0x0f;
  for (let code = 0x20; code <= 0x5f; code++) {
    const rows = getGlyph1bpp(code);
    const base = (code - 0x20) * 32;
    for (let r = 0; r < 8; r++) {
      const b = rows[r];
      for (let pair = 0; pair < 4; pair++) {
        const hi = (b & (0x80 >> (pair * 2))) ? fg : 0;
        const lo = (b & (0x40 >> (pair * 2))) ? fg : 0;
        out[base + r * 4 + pair] = (hi << 4) | lo;
      }
    }
  }
  return out;
}

/**
 * Build 64 Sega Master System VDP Mode 4 planar 4bpp tiles (32 bytes/tile = 2048 bytes)
 * for ASCII 0x20..0x5F (interleaved 4 bitplanes per row). Foreground uses color index 1.
 */
export function buildSmsVdpFont4bpp() {
  const out = new Uint8Array(64 * 32);
  for (let code = 0x20; code <= 0x5f; code++) {
    const rows = getGlyph1bpp(code);
    const base = (code - 0x20) * 32;
    for (let r = 0; r < 8; r++) {
      out[base + r * 4 + 0] = rows[r]; // bitplane 0 -> color index 1
      out[base + r * 4 + 1] = 0;
      out[base + r * 4 + 2] = 0;
      out[base + r * 4 + 3] = 0;
    }
  }
  return out;
}
