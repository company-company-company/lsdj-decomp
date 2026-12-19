#!/usr/bin/env python3
"""Audit inherited LSDj symbols across two ROM revisions.

The 9.4.0 symbol maps are semantic documentation, but their addresses are not
automatically valid for 9.4.2.  This tool maps each upstream symbol using exact
byte anchors around the label and compares the result with the tracked 9.4.2
map.  It never copies either ROM into the repository.
"""

from __future__ import annotations

import argparse
import collections
import dataclasses
import hashlib
import pathlib
import re
import sys


BANK_SIZE = 0x4000
ROM_SIZE = 0x100000
OLD_SHA1 = "58ba2e44c726c61d8c91423ec82152319dddc2ca"
NEW_SHA1 = "200fe7ffb1b7933de32bb6b528d97457ee6a6558"
SYMBOL_RE = re.compile(r"^\s*([0-9a-fA-F]{4})\s+(\S+)")


@dataclasses.dataclass(frozen=True)
class Symbol:
    bank: int
    address: int
    name: str

    @property
    def offset(self) -> int:
        return self.address if self.bank == 0 else self.address - 0x4000


@dataclasses.dataclass(frozen=True)
class Mapping:
    address: int | None
    confidence: str
    anchors: int
    delta: int | None


def parse_symbols(directory: pathlib.Path) -> list[Symbol]:
    symbols: list[Symbol] = []
    for path in sorted(directory.glob("bank*.sym")):
        try:
            bank = int(path.stem[4:], 16)
        except ValueError:
            continue
        for raw_line in path.read_text().splitlines():
            match = SYMBOL_RE.match(raw_line)
            if not match:
                continue
            address = int(match.group(1), 16)
            if bank == 0:
                if not 0 <= address < 0x4000:
                    continue
            elif not 0x4000 <= address < 0x8000:
                continue
            name = match.group(2)
            symbols.append(Symbol(bank, address, name))
    return symbols


def bank_bytes(rom: bytes, bank: int) -> bytes:
    start = bank * BANK_SIZE
    return rom[start : start + BANK_SIZE]


def unique_window_index(data: bytes, width: int) -> dict[bytes, int]:
    positions: dict[bytes, int] = {}
    repeated: set[bytes] = set()
    for pos in range(len(data) - width + 1):
        window = data[pos : pos + width]
        if window in positions:
            repeated.add(window)
        else:
            positions[window] = pos
    for window in repeated:
        positions.pop(window, None)
    return positions


def parse_overrides(path: pathlib.Path | None) -> dict[tuple[int, int, str], Mapping]:
    overrides: dict[tuple[int, int, str], Mapping] = {}
    if path is None or not path.exists():
        return overrides
    for line_number, raw_line in enumerate(path.read_text().splitlines(), 1):
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        fields = line.split("\t", 4)
        if len(fields) < 4:
            raise ValueError(f"{path}:{line_number}: expected BANK, OLD, NEW/DROP, NAME")
        bank = int(fields[0], 16)
        old_address = int(fields[1], 16)
        name = fields[3]
        if fields[2].upper() == "DROP":
            mapping = Mapping(None, "removed", 0, None)
        else:
            new_address = int(fields[2], 16)
            mapping = Mapping(new_address, "manual", 0, new_address - old_address)
        key = (bank, old_address, name)
        if key in overrides:
            raise ValueError(f"{path}:{line_number}: duplicate override for {key}")
        overrides[key] = mapping
    return overrides


def map_symbol(
    symbol: Symbol,
    old_bank: bytes,
    new_bank: bytes,
    new_unique: dict[bytes, int],
    width: int,
    radius: int,
) -> Mapping:
    old_pos = symbol.offset
    if old_pos + width <= BANK_SIZE:
        direct = new_unique.get(old_bank[old_pos : old_pos + width])
        if direct is not None:
            address = direct if symbol.bank == 0 else direct + 0x4000
            return Mapping(address, "exact", 1, direct - old_pos)

    deltas: collections.Counter[int] = collections.Counter()
    lo = max(0, old_pos - radius)
    hi = min(BANK_SIZE - width, old_pos + radius)
    for anchor_pos in range(lo, hi + 1):
        mapped_pos = new_unique.get(old_bank[anchor_pos : anchor_pos + width])
        if mapped_pos is not None:
            deltas[mapped_pos - anchor_pos] += 1

    if not deltas:
        return Mapping(None, "unmapped", 0, None)
    ranked = deltas.most_common(2)
    delta, count = ranked[0]
    runner_up = ranked[1][1] if len(ranked) > 1 else 0
    # Require multiple independent overlapping anchors and a clear winner.
    if count < width or count < runner_up * 2:
        return Mapping(None, "ambiguous", count, delta)
    mapped_pos = old_pos + delta
    if not 0 <= mapped_pos < BANK_SIZE:
        return Mapping(None, "unmapped", count, delta)
    address = mapped_pos if symbol.bank == 0 else mapped_pos + 0x4000
    return Mapping(address, "inferred", count, delta)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--old-rom", type=pathlib.Path, required=True)
    parser.add_argument("--new-rom", type=pathlib.Path, default=pathlib.Path("baserom.gb"))
    parser.add_argument("--old-symbols", type=pathlib.Path, required=True)
    parser.add_argument("--new-symbols", type=pathlib.Path, default=pathlib.Path("symbols"))
    parser.add_argument(
        "--overrides",
        type=pathlib.Path,
        default=pathlib.Path("symbols/version-9.4.0-to-9.4.2.tsv"),
        help="reviewed mappings for labels inside changed byte regions",
    )
    parser.add_argument("--window", type=int, default=12)
    parser.add_argument("--radius", type=int, default=96)
    parser.add_argument("--show", choices=("all", "differences", "actionable"), default="actionable")
    parser.add_argument(
        "--rewrite-dir",
        type=pathlib.Path,
        help="write remapped copies of the current symbol maps to this directory",
    )
    args = parser.parse_args()

    old_rom = args.old_rom.read_bytes()
    new_rom = args.new_rom.read_bytes()
    if len(old_rom) != ROM_SIZE or len(new_rom) != ROM_SIZE:
        parser.error("both ROMs must be exactly 1 MiB")
    old_sha1 = hashlib.sha1(old_rom).hexdigest()
    new_sha1 = hashlib.sha1(new_rom).hexdigest()
    if old_sha1 != OLD_SHA1:
        parser.error(f"old ROM SHA-1 is {old_sha1}, expected LSDj 9.4.0 {OLD_SHA1}")
    if new_sha1 != NEW_SHA1:
        parser.error(f"new ROM SHA-1 is {new_sha1}, expected LSDj 9.4.2 {NEW_SHA1}")
    if args.window < 4 or args.radius < args.window:
        parser.error("--window must be >= 4 and --radius must be >= --window")

    old_symbols = parse_symbols(args.old_symbols)
    new_symbols = parse_symbols(args.new_symbols)
    try:
        overrides = parse_overrides(args.overrides)
    except ValueError as error:
        parser.error(str(error))
    current: dict[tuple[int, str], set[int]] = collections.defaultdict(set)
    for sym in new_symbols:
        current[(sym.bank, sym.name)].add(sym.address)
    current_keys = {(sym.bank, sym.address, sym.name) for sym in new_symbols}
    summaries: collections.Counter[str] = collections.Counter()
    rows: list[tuple[Symbol, Mapping, int | None, str]] = []

    for bank in sorted({sym.bank for sym in old_symbols}):
        old_data = bank_bytes(old_rom, bank)
        new_data = bank_bytes(new_rom, bank)
        index = unique_window_index(new_data, args.window)
        for symbol in (sym for sym in old_symbols if sym.bank == bank):
            mapping = overrides.get(
                (symbol.bank, symbol.address, symbol.name),
                map_symbol(symbol, old_data, new_data, index, args.window, args.radius),
            )
            tracked_addresses = current.get((bank, symbol.name), set())
            tracked = symbol.address if symbol.address in tracked_addresses else None
            if mapping.address is not None and mapping.address in tracked_addresses:
                tracked = mapping.address
            if mapping.confidence == "removed":
                status = (
                    "verified-removed"
                    if (bank, symbol.address, symbol.name) not in current_keys
                    else "stale-removal"
                )
            elif mapping.address is None:
                status = mapping.confidence
            elif tracked is None:
                status = "missing"
            elif tracked == mapping.address:
                status = "verified"
            else:
                status = "stale"
            summaries[status] += 1
            rows.append((symbol, mapping, tracked, status))

    print("bank\told\tmapped\ttracked\tconfidence\tanchors\tstatus\tname")
    for symbol, mapping, tracked, status in rows:
        if args.show == "differences" and status == "verified":
            continue
        if args.show == "actionable" and status not in {"stale", "missing", "stale-removal"}:
            continue
        mapped = f"{mapping.address:04X}" if mapping.address is not None else "----"
        tracked_text = f"{tracked:04X}" if tracked is not None else "----"
        print(
            f"{symbol.bank:02X}\t{symbol.address:04X}\t{mapped}\t{tracked_text}\t"
            f"{mapping.confidence}\t{mapping.anchors}\t{status}\t{symbol.name}"
        )

    if args.rewrite_dir:
        args.rewrite_dir.mkdir(parents=True, exist_ok=True)
        mapped_by_source = {
            (symbol.bank, symbol.address, symbol.name): mapping.address
            for symbol, mapping, _, _ in rows
            if mapping.address is not None
        }
        for source in sorted(args.new_symbols.glob("bank*.sym")):
            bank = int(source.stem[4:], 16)
            output: list[str] = []
            for line in source.read_text().splitlines(keepends=True):
                match = SYMBOL_RE.match(line)
                if not match:
                    output.append(line)
                    continue
                address = int(match.group(1), 16)
                mapped = mapped_by_source.get((bank, address, match.group(2)))
                if mapped is None or mapped == address:
                    output.append(line)
                else:
                    start, end = match.span(1)
                    output.append(line[:start] + f"{mapped:04X}" + line[end:])
            (args.rewrite_dir / source.name).write_text("".join(output))
    print("summary\t" + " ".join(f"{key}={summaries[key]}" for key in sorted(summaries)), file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
