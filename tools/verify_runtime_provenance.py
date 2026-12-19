#!/usr/bin/env python3
"""Verify hashed ROM ranges and optional local GBDK source provenance."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--rom", type=Path, default=ROOT / "baserom.gb")
    parser.add_argument("--gbdk", type=Path)
    parser.add_argument(
        "--manifest", type=Path, default=ROOT / "tools/runtime_provenance.json"
    )
    args = parser.parse_args()
    manifest = json.loads(args.manifest.read_text())
    rom = args.rom.read_bytes()
    total = 0
    for entry in manifest["ranges"]:
        start, end = int(entry["start"], 0), int(entry["end"], 0)
        actual = digest(rom[start:end])
        if actual != entry["rom_sha256"]:
            raise SystemExit(f"error: ROM provenance mismatch for {entry['name']}")
        if args.gbdk is not None:
            source = args.gbdk / entry["source"]
            if digest(source.read_bytes()) != entry["source_sha256"]:
                raise SystemExit(f"error: upstream source mismatch for {entry['name']}")
        size = end - start
        total += size
        print(f"VERIFIED {entry['name']:<38} {size:>3} bytes")
    suffix = " + upstream sources" if args.gbdk is not None else ""
    print(f"==> {len(manifest['ranges'])} ranges / {total} ROM bytes{suffix}")


if __name__ == "__main__":
    main()
