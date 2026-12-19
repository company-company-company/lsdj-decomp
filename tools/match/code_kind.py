#!/usr/bin/env python3
"""Audit: which routines in the ROM were compiled C, and which hand-written asm?

The criteria and the hand-checked lists come from tools/match/code_kind.py in
gmoben/lsdj-decompiled (MIT), adapted to this repository's generated
disassembly and inventory. Run `make compare` first so src/bank*.asm exists.

  * SDCC 2.2.1 reaches locals and arguments with `ld hl, sp+N` / `add sp, N`
    and branches with `jp cc`.
  * It never addresses memory absolutely (`ld a,[nn]`, `ld [nn],a`,
    `ld [nn],sp`), never uses `[hl-]` and never returns with `reti`. Any of
    those marks hand-written code.
  * More `jr` than `jp cc` and no stack-frame access: hand-written.

Kinds: matched (in the C inventory), C (compiled, not matched), C? (short
leaf with no distinguishing feature), asm, lib (GBDK/SDCC library assembly),
tiny (under 6 instructions), data-C? (carved as data but opens with SDCC's
`push bc`).

Usage: tools/match/code_kind.py [--list] [--json FILE]
"""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

# Hand-written routines the heuristics misfile, each checked by hand upstream
# (register-passing helpers, conditional returns mid-routine, tail jumps,
# `ldh a,(c)` kernels). Keyed by bank and 9.4.2 address; upstream's name follows.
KNOWN_ASM = {
    "00:$01aa",  # InitializeSerial
    "00:$0300",  # VibratoOffsetJumps
    "00:$1478",  # KitIndexToBank
    "00:$1482",  # DebugTrap
    "00:$17e1",  # AnyChannelFlagSet
    "00:$17ec",  # WriteVramByteSafe
    "00:$1ba1",  # SoundInterpolateResume
    "00:$24da",  # RedrawScreen
    "00:$2eaa",  # DrawTileRun
    "00:$336f",  # LoadTilesDispatch
    "00:$337d",  # RequestTileSlot
    "00:$3416",  # SwitchToDoubleSpeed
    "01:$7dfa",  # CopyScreenMapCgb
    "01:$7e4d",  # CopyScreenMapDmg
    "01:$7e73",  # SaveCrashStack
    "01:$7ed2",  # LoadObjPalette
    "02:$43ce",  # SoundCommandTableJump
    "02:$46c7",  # SoundClearChannelCommandSlots
    "02:$4c30",  # SoundAdvanceChannelCursors
    "02:$4e28",  # SoundStepTableHopCount
    "02:$4e72",  # SoundDeactivateChannel
    "02:$5072",  # SoundRandom15
    "02:$558d",  # SoundApplyTableTranspose
    "02:$55b8",  # SoundCountdownStep
    "02:$5755",  # SoundReadTableEnvelope
    "02:$5887",  # SoundReadTableTranspose
    "02:$58d1",  # SoundFillFF
    "02:$593e",  # SoundSetupChannel
    "02:$6014",  # SoundTriggerNote
    "02:$6253",  # Command_M
    "06:$784c",  # ShiftScopeSamples
    "06:$786f",  # DrawScopePoint
    "07:$720a",  # DrawHexOrDashes
    "07:$73f5",  # ScanSongSram
    "07:$7422",  # WriteSongSramBytes
    "1c:$7109",  # FileBlockPointerValid
    "1c:$711f",  # ReadWorkingSongByte
    "1c:$715b",  # WriteCompressedByte
    "1c:$741d",  # FilePutDecompressByte
    "1c:$753e",  # EmitDefaultWave
    "1c:$758e",  # EmitDefaultInstrument
}

# GBDK 2.95 / SDCC 2.2.1 library assembly linked into bank 0: not LSDj's C.
LIBRARY = {
    "00:$33eb",  # randw
    "00:$3707",  # DivS8
    "00:$3713",  # ModS8
    "00:$371e",  # DivS16
    "00:$372f",  # ModS16
    "00:$373e",  # DivU8
    "00:$374a",  # ModU8
    "00:$3755",  # DivU16
    "00:$3766",  # ModU16
    "00:$3775",  # DivModS8
    "00:$377d",  # DivModS16
    "00:$37b3",  # DivModU8
    "00:$37b6",  # DivModU16
    "00:$3801",  # DivStep
    "00:$3818",  # initrand
    "00:$3823",  # strcpy
    "00:$3835",  # memcpy
    "00:$3855",  # StringCompare
    "00:$3894",  # MulU8
    "00:$38a0",  # MulU16
    "00:$38b1",  # MulCharToInt
    "00:$38b4",  # MulInt
    "00:$38ca",  # set_bkg_palette
    "00:$390d",  # joypad
    "00:$393b",  # DelayTicks
    "00:$3958",  # DelayLoop
    "00:$3975",  # delay
    "00:$39bf",  # set_bkg_tiles
    "00:$39d3",  # set_xy_wtt
    "00:$39e4",  # set_xy_btt
}

LABEL = re.compile(r"^([A-Za-z_]\w*)::?\s*(?:;.*)?$")
JPCC = re.compile(r"^jp (nz|z|nc|c),")
ABSOLUTE = re.compile(r"^ld (a, \[(?!(?:hl[+-]?|de|bc|c)\])[^\]]+\]|\[(?!(?:hl[+-]?|de|bc|c)\])[^\]]+\], (a|sp))$")
AT = re.compile(r";\s*\$([0-9a-f]{4}):\s*((?:[0-9a-f]{2}\s?)*)")
KINDS = ("matched", "C", "C?", "asm", "lib", "tiny", "data-C?")


def classify_bank(path: Path, rom: bytes) -> dict[str, tuple[str, int, int]]:
    """label -> (kind, address, code bytes) for one generated bank."""
    bank = int(path.stem[4:], 16)
    routines: dict[str, dict] = {}
    current = None
    for line in path.read_text().splitlines():
        found = LABEL.match(line)
        if found:
            current = routines.setdefault(found.group(1), dict(text=[], bytes=0, data=0,
                                                              matched=False, at=None))
            continue
        body = line.split(";")[0].strip()
        if current is None or not body or body.startswith(("SECTION", ".")) or body.endswith(":"):
            continue
        where = AT.search(line)
        if where and current["at"] is None:
            current["at"] = int(where.group(1), 16)
        size = len(where.group(2).split()) if where else 0
        if body.startswith("INCLUDE") and "build/matched/" in line:
            current["matched"] = True
        elif body.startswith(("db", "dw", "ds", "INCBIN")):
            current["data"] += size
        else:
            current["text"].append(body)
            current["bytes"] += size
    out = {}
    for name, r in routines.items():
        key = f"{bank:02x}:${r['at'] or 0:04x}"
        text = r["text"]
        if r["matched"]:
            kind = "matched"
        elif not text:
            offset = None if r["at"] is None else bank * 0x4000 + (r["at"] - 0x4000 if bank else r["at"])
            if not r["data"] or offset is None or rom[offset] != 0xC5:
                continue
            kind = "data-C?"
        elif key in LIBRARY:
            kind = "lib"
        elif key in KNOWN_ASM or any(ABSOLUTE.match(s) or s == "reti" or "[hl-]" in s for s in text):
            kind = "asm"
        elif len(text) < 6:
            kind = "tiny"
        else:
            frame = sum(s.startswith(("ld hl, sp+", "add sp,")) for s in text)
            jr = sum(s.startswith("jr ") for s in text)
            jpcc = sum(bool(JPCC.match(s)) for s in text)
            kind = "C" if frame else ("asm" if jr > jpcc else "C?")
        out[name] = (kind, r["at"] or 0, r["bytes"] or r["data"])
    return out


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--rom", type=Path, default=ROOT / "baserom.gb")
    parser.add_argument("--list", action="store_true", help="list every routine that is not matched, asm or lib")
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    manifest = json.loads((ROOT / "tools/match/functions.json").read_text())
    total_n, total_b, everything = dict.fromkeys(KINDS, 0), dict.fromkeys(KINDS, 0), {}
    print("bank  " + " ".join(f"{k:>8s}" for k in KINDS))
    for path in sorted((ROOT / "src").glob("bank*.asm")):
        kinds = classify_bank(path, rom)
        count = dict.fromkeys(KINDS, 0)
        for name, (kind, at, size) in kinds.items():
            count[kind] += 1
            total_n[kind] += 1
            total_b[kind] += size
            everything[f"{path.stem[4:]}:{name}"] = dict(kind=kind, address=f"${at:04x}", bytes=size)
        print(f"${path.stem[4:].upper():4s} " + " ".join(f"{count[k]:8d}" for k in KINDS))
        if args.list:
            for name, (kind, at, size) in kinds.items():
                if kind in ("C", "C?", "tiny", "data-C?"):
                    print(f"        {kind:8s} ${at:04x} {size:5d} B  {name}")
    total_b["matched"] = sum(e["size"] for e in manifest)
    print("all   " + " ".join(f"{total_n[k]:8d}" for k in KINDS))
    print("bytes " + " ".join(f"{total_b[k]:8d}" for k in KINDS))
    print(f"inventory: {len(manifest)} functions / {sum(e['size'] for e in manifest)} bytes")
    if args.json:
        args.json.write_text(json.dumps(everything, indent=1, sort_keys=True) + "\n")


if __name__ == "__main__":
    main()
