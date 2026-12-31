#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
CA65="${CA65:-/opt/homebrew/bin/ca65}"
LD65="${LD65:-/opt/homebrew/bin/ld65}"

if [[ ! -x "$CA65" || ! -x "$LD65" ]]; then
  echo "Error: ca65/ld65 not found at $CA65 / $LD65" >&2
  exit 1
fi

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

cat > "$TMP_DIR/unrom.cfg" <<'EOF'
MEMORY {
    ZP:   start = $0000, size = $0100, type = rw, define = yes;
    PRG:  start = $C000, size = $3FFA, file = %O, fill = yes, fillval = $FF;
    VECS: start = $FFFA, size = $0006, file = %O, fill = yes, fillval = $00;
}
SEGMENTS {
    ZEROPAGE: load = ZP,   type = zp;
    CODE:     load = PRG,  type = ro, start = $C000;
    VECTORS:  load = VECS, type = ro, start = $FFFA;
}
EOF

"$CA65" --cpu 6502 -o "$TMP_DIR/nes-jukebox.o" "$ROOT_DIR/src/nes-jukebox.s"
"$LD65" -C "$TMP_DIR/unrom.cfg" -m "$TMP_DIR/nes-jukebox.map" -o "$TMP_DIR/nes-jukebox.bin" "$TMP_DIR/nes-jukebox.o"

node - "$TMP_DIR/nes-jukebox.bin" "$TMP_DIR/nes-jukebox.map" "$ROOT_DIR/src/nes-rom.js" <<'NODE'
const fs = require("fs");
const [binPath, mapPath, romJsPath] = process.argv.slice(2);
const bin = fs.readFileSync(binPath);
if (bin.length !== 16384) {
  throw new Error(`Expected 16384-byte fixed bank, got ${bin.length}`);
}

// Find end of CODE segment from linker map
const mapText = fs.readFileSync(mapPath, "utf8");
const m = mapText.match(/CODE\s+00C000\s+00([0-9A-Fa-f]{4})\s+00([0-9A-Fa-f]{4})/);
if (!m) {
  throw new Error("Could not parse CODE segment size from linker map");
}
const codeSize = parseInt(m[2], 16);
if (codeSize > 0x2000) {
  throw new Error(`CODE segment (${codeSize} bytes) overlaps $E000 metadata block!`);
}

const codeSlice = bin.subarray(0, codeSize);
const vecSlice = bin.subarray(0x3FFA, 0x4000);
const codeB64 = Buffer.from(codeSlice).toString("base64");
const vecB64 = Buffer.from(vecSlice).toString("base64");

const nmi = vecSlice[0] | (vecSlice[1] << 8);
const rst = vecSlice[2] | (vecSlice[3] << 8);
const irq = vecSlice[4] | (vecSlice[5] << 8);

console.log(
  `Assembled src/nes-jukebox.s: CODE=${codeSize} bytes ($C000-$${(0xC000 + codeSize - 1)
    .toString(16)
    .toUpperCase()}), NMI=$${nmi.toString(16).toUpperCase()}, RESET=$${rst
    .toString(16)
    .toUpperCase()}, IRQ=$${irq.toString(16).toUpperCase()}`
);

if (fs.existsSync(romJsPath)) {
  let src = fs.readFileSync(romJsPath, "utf8");
  const next = src
    .replace(
      /const NES_KERNEL_CODE_B64 = "[^"]*";/,
      `const NES_KERNEL_CODE_B64 = "${codeB64}";`
    )
    .replace(
      /const NES_KERNEL_VECS_B64 = "[^"]*";/,
      `const NES_KERNEL_VECS_B64 = "${vecB64}";`
    );
  if (next === src) {
    console.log("src/nes-rom.js already up to date (or markers not yet present).");
  } else {
    fs.writeFileSync(romJsPath, next, "utf8");
    console.log("Updated embedded 6502 kernel in src/nes-rom.js");
  }
} else {
  console.log("CODE_B64=" + codeB64);
  console.log("VECS_B64=" + vecB64);
}
NODE
