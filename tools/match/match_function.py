#!/usr/bin/env python3
"""Compile one C function with LSDj's compiler model and compare its bytes with the ROM."""
from __future__ import annotations

import argparse
import os
import re
import shutil
import tempfile
from contextlib import contextmanager
from pathlib import Path

import model

ROOT = Path(__file__).resolve().parents[2]
NATIVE_GBDK = Path(os.environ.get("GBDK_295_NATIVE", ROOT / "toolchain/gbdk-2.95-source/sdcc"))
INCLUDE_DIRS = (ROOT / "vendor/lsdj-decompiled/c/include",)
BANK_SIZE = 0x4000


@contextmanager
def compilation_workspace(capture_dir: Path | None = None):
    base = ROOT / "build/native-temp"
    base.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=base, prefix="match-") as tmp:
        work = Path(tmp)
        try:
            yield work
        finally:
            if capture_dir is not None:
                capture_dir.mkdir(parents=True, exist_ok=True)
                for name in ("unit.c", "unit.i", "unit.asm", "unit.lst", "unit.o"):
                    if (work / name).is_file():
                        shutil.copyfile(work / name, capture_dir / name)


def compile_listing(c_path: Path, func: str,
                    capture_dir: Path | None = None) -> tuple[str, str, str]:
    """Return (assembly, listing, object) for one function of a C source."""
    bin_dir = NATIVE_GBDK / "bin"
    for name in ("sdcc", "sdcpp", "as-gbz80"):
        if not (bin_dir / name).is_file():
            raise SystemExit("error: compiler build missing: " + name
                             + " (run tools/toolchain/build_native295.sh)")
    with compilation_workspace(capture_dir) as work:
        return model.compile_function(work, bin_dir, c_path, func, INCLUDE_DIRS)


def label_addr(listing: str, name: str) -> int | None:
    match = re.search(rf"(?<![\w$]){re.escape(name)} +([0-9A-Fa-f]{{4}})\b", listing)
    if match:
        return int(match.group(1), 16)
    # ASxxxx truncates long names in its symbol table, but not in source rows.
    # Require the exact label definition, an address, and a listing line number.
    definitions = re.findall(
        rf"^[ \t]*([0-9A-Fa-f]{{4}})[ \t]+[0-9]+[ \t]+"
        rf"{re.escape(name)}:[ \t]*(?:;[^\n]*)?$", listing, re.M)
    addresses = {int(value, 16) for value in definitions}
    if len(addresses) > 1:
        raise SystemExit(f"error: conflicting listing definitions for {name!r}")
    return next(iter(addresses)) if addresses else None


def code_map(listing: str) -> dict[int, int]:
    result: dict[int, int] = {}
    for line in listing.splitlines():
        match = re.match(r"\s*([0-9A-Fa-f]{4}) (.*)$", line)
        if not match:
            continue
        byte_run = re.match(r"((?:[0-9A-Fa-f]{2} )*[0-9A-Fa-f]{2})(?: |$)", match.group(2))
        if byte_run:
            base = int(match.group(1), 16)
            result.update((base + i, int(value, 16)) for i, value in enumerate(byte_run.group(1).split()))
    return result


def relocated_code_map(
    listing: str,
    rel: str,
    area_base: int | None,
    external_symbols: dict[str, int],
    bounds: tuple[int, int],
) -> dict[int, int]:
    """Link code and explicitly placed ASxxxx data areas."""
    areas = [fields[1] for line in rel.splitlines()
             if len(fields := line.split()) >= 2 and fields[0] == 'A']
    emitted = code_map(listing)
    symbol_names = [fields[1] for line in rel.splitlines()
                    if (fields := line.split()) and fields[0] == "S"]
    current_text: list[int] | None = None
    current_offset = 0
    for line in rel.splitlines():
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "T":
            current_text = [int(value, 16) for value in fields[1:]]
            if len(current_text) < 2:
                raise SystemExit("error: malformed ASxxxx T record")
            current_offset = current_text[0] | current_text[1] << 8
            continue
        if fields[0] != "R" or current_text is None:
            continue
        record = [int(value, 16) for value in fields[1:]]
        if len(record) < 4 or (len(record) - 4) % 4:
            raise SystemExit("error: malformed ASxxxx R record")
        current_area = record[2] | record[3] << 8
        shrunk_bytes = 0
        for index in range(4, len(record), 4):
            mode, byte_index, target_low, target_high = record[index:index + 4]
            target = target_low | target_high << 8
            if mode & 0xF0 == 0xF0:
                raise SystemExit("error: extended ASxxxx relocation modes are not supported")
            byte_object = bool(mode & 0x01)
            two_byte_object = byte_object and bool(mode & 0x08)
            if byte_index < 2:
                raise SystemExit("error: malformed ASxxxx relocation byte index")
            data_index = byte_index - 2 - shrunk_bytes
            address = current_offset + data_index
            if not bounds[0] <= address < bounds[1]:
                if two_byte_object:
                    shrunk_bytes += 1
                continue
            unsupported = mode & ~(0x80 | 0x10 | 0x08 | 0x02 | 0x01)
            if unsupported or (byte_object and not two_byte_object):
                raise SystemExit(f"error: unsupported relocation mode ${mode:02X}")
            if two_byte_object:
                if byte_index + 1 >= len(current_text):
                    raise SystemExit("error: ASxxxx byte relocation exceeds its T record")
                value = current_text[byte_index] | current_text[byte_index + 1] << 8
            else:
                if address + 1 not in emitted:
                    raise SystemExit(
                        f"error: ASxxxx word relocation exceeds emitted code at ${address:04X}"
                    )
                value = emitted[address] | emitted[address + 1] << 8
            if mode & 0x02:
                try:
                    symbol_name = symbol_names[target]
                except IndexError:
                    raise SystemExit(f"error: invalid ASxxxx symbol index {target}")
                lookup_names = (symbol_name, symbol_name.lstrip("_"))
                resolved = next((external_symbols[name] for name in lookup_names
                                 if name in external_symbols), None)
                if resolved is None:
                    raise SystemExit(
                        f"error: unresolved external relocation {symbol_name!r} "
                        f"at function offset ${address - bounds[0]:04X}; "
                        f"pass --symbol {symbol_name.lstrip('_')}=ADDRESS"
                    )
                value = (value + resolved) & 0xFFFF
            elif target == current_area:
                if area_base is None:
                    raise SystemExit(
                        "error: --search cannot place local relocations without a logical "
                        "address; pass --offset or --address"
                    )
                value = (value + area_base) & 0xFFFF
            elif target < len(areas) and 'area:' + areas[target] in external_symbols:
                value = (value + external_symbols['area:' + areas[target]]) & 0xffff
            else:
                raise SystemExit(
                    f"error: unresolved area relocation {target} at "
                    f"function offset ${address - bounds[0]:04X}"
                )
            if byte_object:
                emitted[address] = value >> 8 if mode & 0x80 else value & 0xFF
            else:
                emitted[address] = value & 0xFF
                emitted[address + 1] = value >> 8
            if two_byte_object:
                shrunk_bytes += 1
    return emitted


def function_bounds(listing: str, func: str) -> tuple[int, int]:
    start = label_addr(listing, f"___{func}_start")
    end = label_addr(listing, f"___{func}_end")
    if start is None or end is None:
        available = sorted(set(re.findall(r"___(.+?)_start +[0-9A-Fa-f]{4}\b", listing)))
        raise SystemExit(f"error: function {func!r} not found; available: {', '.join(available)}")
    return start, end


def function_bytes(
    listing: str,
    func: str,
    rel: str | None = None,
    area_base: int | None = 0,
    external_symbols: dict[str, int] | None = None,
) -> bytes:
    start, end = function_bounds(listing, func)
    emitted = (relocated_code_map(listing, rel, area_base, external_symbols or {}, (start, end))
               if rel is not None else code_map(listing))
    try:
        return bytes(emitted[address] for address in range(start, end))
    except KeyError as error:
        raise SystemExit(f"error: relocation or non-contiguous code at ${error.args[0]:04X}")


def location(offset: int) -> str:
    bank = offset // BANK_SIZE
    address = offset % BANK_SIZE + (0 if bank == 0 else 0x4000)
    return f"bank ${bank:02X}:${address:04X}"


def logical_address(offset: int) -> int:
    bank = offset // BANK_SIZE
    return offset % BANK_SIZE + (0 if bank == 0 else 0x4000)


def parse_symbol(value: str) -> tuple[str, int]:
    try:
        name, address = value.split("=", 1)
        if not name:
            raise ValueError
        parsed = int(address, 0)
        if not 0 <= parsed <= 0xFFFF:
            raise ValueError
        return name, parsed
    except ValueError:
        raise argparse.ArgumentTypeError("expected NAME=ADDRESS (for example strcpy=0x3823)")


def write_verified_include(path: Path, code: bytes) -> None:
    """Emit already-verified compiler bytes in the shared RGBDS format."""
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = ["; GENERATED by tools/match/match_function.py -- do not edit."]
    for index in range(0, len(code), 16):
        lines.append("\tdb " + ", ".join(f"${value:02x}" for value in code[index:index + 16]))
    path.write_text("\n".join(lines) + "\n")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--c", required=True, type=Path)
    parser.add_argument("--func", required=True)
    parser.add_argument("--rom", type=Path, default=ROOT / "baserom.gb")
    parser.add_argument("--offset", type=lambda value: int(value, 0))
    parser.add_argument(
        "--address", type=lambda value: int(value, 0),
        help="link at a logical Game Boy address without comparing a ROM",
    )
    parser.add_argument("--search", action="store_true")
    parser.add_argument("--show-asm", action="store_true")
    parser.add_argument(
        "--expect", help="require this whitespace-separated hexadecimal byte sequence",
    )
    parser.add_argument(
        "--output-inc", type=Path,
        help="write verified compiled bytes as a generated RGBDS include",
    )
    parser.add_argument(
        "--symbol", action="append", default=[], type=parse_symbol,
        metavar="NAME=ADDRESS", help="resolve one external symbol; repeatable",
    )
    args = parser.parse_args()
    if args.output_inc is not None and args.offset is None and args.expect is None:
        parser.error("--output-inc requires --offset or --expect verification")
    if args.offset is not None and args.address is not None:
        parser.error("--offset and --address are mutually exclusive")
    if args.offset is not None and args.offset < 0:
        parser.error("--offset must not be negative")
    if args.address is not None and not 0 <= args.address <= 0xFFFF:
        parser.error("--address must fit in 16 bits")
    symbol_names = [name for name, _ in args.symbol]
    if len(symbol_names) != len(set(symbol_names)):
        parser.error("duplicate --symbol name")
    assembly, listing, rel = compile_listing(args.c, args.func)
    start, _ = function_bounds(listing, args.func)
    target_address = (logical_address(args.offset) if args.offset is not None else args.address)
    area_base = (target_address - start if target_address is not None else
                 None if args.search else 0)
    code = function_bytes(listing, args.func, rel, area_base, dict(args.symbol))
    if args.show_asm:
        print(assembly)
    print(f"compiled {len(code)} bytes: {code.hex(' ')}")
    if args.expect is not None:
        try:
            expected = bytes.fromhex(args.expect)
        except ValueError as error:
            raise SystemExit(f"error: invalid --expect byte sequence: {error}")
        if code != expected:
            print(f"expected {len(expected)} bytes: {expected.hex(' ')}")
            raise SystemExit(2)
        print("==> EXPECTED BYTES MATCH")
    if args.offset is not None:
        rom = args.rom.read_bytes()
        if args.offset + len(code) > len(rom):
            parser.error("--offset plus function length exceeds the ROM")
        target = rom[args.offset:args.offset + len(code)]
        print(f"ROM @ 0x{args.offset:06X} ({location(args.offset)}): {target.hex(' ')}")
        if target != code:
            raise SystemExit(2)
        print("==> MATCH")
    if args.search:
        rom = args.rom.read_bytes()
        hits = [index for index in range(len(rom)) if rom.startswith(code, index)]
        print(f"==> {len(hits)} hit(s)")
        for hit in hits:
            print(f"0x{hit:06X} {location(hit)}")
    if args.output_inc is not None:
        write_verified_include(args.output_inc, code)


if __name__ == "__main__":
    main()
