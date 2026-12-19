#!/usr/bin/env python3
"""Compile one C function with SDCC 2.2.1 and compare its bytes with the ROM."""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from contextlib import contextmanager
from pathlib import Path

from store_literals import fold_constant_stores
from private_reloads import fold_private_reloads
from register_layout import fold_register_layout
from branch_patterns import fold_conditional_trampolines, fold_unsigned_word_limits
from hl_reloads import fold_conditional_hl_reloads
from a_reloads import (fold_conditional_a_reloads, fold_local_reloads,
                       fold_zero_test_reloads, fold_store_zero_tests, fold_stack_register_tests,
                       fold_adjacent_stack_decrements, fold_stack_call_saves,
                       fold_dead_byte_reloads, fold_stack_hram_reloads,
                       fold_transfer_reloads, fold_wram_reloads, fold_dead_wram_stores,
                       fold_guarded_hram_reloads, fold_indexed_hram_reloads,
                       fold_indexed_stack_reloads,
                       fold_register_reloads,
                       fold_dead_saves, fold_stack_updates, fold_stack_forwards,
                       fold_cleanup_reloads, fold_stack_index_reloads)

ROOT = Path(__file__).resolve().parents[2]
GBDK = Path(os.environ.get("GBDK_295", ROOT / "toolchain/gbdk-2.95"))
NATIVE_GBDK = Path(os.environ.get("GBDK_295_NATIVE", ROOT / "toolchain/gbdk-2.95-source/sdcc"))
PREFIX = Path(os.environ.get("WINEPREFIX", ROOT / "toolchain/.wine"))
BANK_SIZE = 0x4000
CROSSOVER = Path("/Applications/CrossOver.app/Contents/SharedSupport/CrossOver/lib/wine/x86_64-unix/wine")


def wine_command() -> str:
    configured = os.environ.get("WINE_CMD")
    if configured:
        return configured
    found = shutil.which("wine")
    if found:
        return found
    if CROSSOVER.is_file():
        return str(CROSSOVER)
    raise SystemExit("error: Wine or CrossOver is required")


def wine_env() -> dict[str, str]:
    env = dict(os.environ)
    env["WINEPREFIX"] = str(PREFIX)
    env["WINEDEBUG"] = "-all"
    overrides = env.get("WINEDLLOVERRIDES", "")
    env["WINEDLLOVERRIDES"] = ";".join(filter(None, (overrides, "winedbg.exe=d")))
    env["WINEPATH"] = "Z:" + str(GBDK / "bin").replace("/", "\\")
    env["GBDKDIR"] = "Z:" + str(GBDK).replace("/", "\\") + "\\"
    return env


def run_exe(name: str, args: list[str], cwd: Path) -> None:
    proc = subprocess.run(
        [wine_command(), str(GBDK / "bin" / name), *args], cwd=cwd,
        env=wine_env(), capture_output=True, text=True, errors="replace",
    )
    if proc.returncode:
        sys.stderr.write(proc.stdout + proc.stderr)
        raise SystemExit(proc.returncode)


def run_native(name: str, args: list[str], cwd: Path) -> None:
    proc = subprocess.run([str(NATIVE_GBDK / "bin" / name), *args], cwd=cwd,
                          capture_output=True, text=True, errors="replace")
    if proc.returncode:
        sys.stderr.write(proc.stdout + proc.stderr)
        raise SystemExit(proc.returncode)


@contextmanager
def compilation_workspace(capture_dir: Path | None = None, native: bool = False):
    drive_c = ROOT / "build/native-temp" if native else PREFIX / "drive_c"
    drive_c.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=drive_c, prefix="match-") as tmp:
        work = Path(tmp)
        try:
            yield work
        finally:
            if capture_dir is not None:
                capture_dir.mkdir(parents=True, exist_ok=True)
                # Fixed compiler artifacts only; never copy runtime configuration.
                for name in ('unit.c', 'unit.i', 'extra.peep', 'unit.asm', 'unit.lst', 'unit.o'):
                    path = work / name
                    if path.is_file():
                        shutil.copyfile(path, capture_dir / name)


def rule_paths(root: Path, value) -> tuple[Path, ...]:
    if isinstance(value, str):
        value = [value]
    if not isinstance(value, list) or not all(isinstance(v, str) and v.strip() for v in value):
        raise ValueError("expected peephole path or list of paths")
    return tuple(root / v for v in value)


def rule_bytes(paths) -> bytes:
    return b"\n".join(path.read_bytes() for path in paths)


def compile_listing(
    c_path: Path, flags: list[str], driver: str, peep_file: Path | list[Path] | tuple[Path, ...] | None,
    fold_stores: bool = False,
    fold_branches: bool = False,
    fold_hl: bool = False,
    fold_a: bool = False,
    fold_local: bool = False,
    fold_zero_test: bool = False,
    fold_dead_byte: bool = False,
    fold_stack_hram: bool = False,
    fold_transfer: bool = False,
    fold_wram: bool = False,
    fold_registers: bool = False,
    drop_dead_saves: bool = False,
    stack_updates: bool = False,
    stack_forwards: bool = False,
    cleanup_reloads: bool = False,
    stack_index_reloads: bool = False,
    dead_wram_stores: bool = False,
    selective_register_reloads: bool = False,
    selective_stack_forwards: bool = False,
    guarded_hram_reloads: bool = False,
    indexed_hram_reloads: bool = False,
    indexed_stack_reloads: bool = False,
    assignment_register_reloads: bool = False,
    selective_zero_test_reloads: bool = False,
    store_zero_tests: bool = False,
    relative_skip_trampolines: bool = False,
    adjacent_stack_decrements: bool = False,
    stack_register_tests: bool = False,
    stack_call_saves: bool = False,
    unsigned_word_limits: bool = False,
    register_layout: bool = False,
    private_reloads: bool = False,
    capture_dir: Path | None = None,
    symbols: dict[str, int] | None = None,
) -> tuple[str, str, str]:
    if driver not in ('lcc', 'sdcc', 'native'):
        raise ValueError('unknown compiler driver')
    if stack_call_saves and driver != 'native':
        raise ValueError('stack call saves require native preprocessed C')
    if driver == 'native':
        for name in ('sdcc', 'sdcpp', 'as-gbz80'):
            if not (NATIVE_GBDK / 'bin' / name).is_file():
                raise SystemExit('error: native GBDK 2.95 build missing: ' + name)
    elif not (GBDK / "bin/sdcc.exe").is_file():
        raise SystemExit("error: run tools/toolchain/fetch_gbdk295.sh first")
    with compilation_workspace(capture_dir, native=driver == 'native') as work:
        shutil.copyfile(c_path, work / "unit.c")
        compiler_flags = list(flags)
        if peep_file:
            paths = [peep_file] if isinstance(peep_file, Path) else peep_file
            (work / "extra.peep").write_bytes(rule_bytes(paths))
            if driver == "lcc":
                compiler_flags += ["-Wf--peep-file", "-Wfextra.peep"]
            else:
                compiler_flags += ["--peep-file", "extra.peep"]
        transforms = [
            (fold_stores, fold_constant_stores),
            (fold_branches or relative_skip_trampolines, lambda asm: fold_conditional_trampolines(
                asm, relative_skips_only=relative_skip_trampolines)),
            (fold_hl, fold_conditional_hl_reloads),
            (fold_a, lambda asm: fold_conditional_a_reloads(
                asm, private_spills=bool(source) and not re.search(r'\b_*(?:volatile|asm)_*\b', source))),
            (guarded_hram_reloads, lambda asm: fold_guarded_hram_reloads(asm, symbols or {})),
            (indexed_hram_reloads, lambda asm: fold_indexed_hram_reloads(asm, symbols or {})),
            (indexed_stack_reloads, lambda asm: fold_indexed_stack_reloads(asm, symbols or {})),
            (fold_local, fold_local_reloads),
            (cleanup_reloads, fold_cleanup_reloads),
            (stack_index_reloads, fold_stack_index_reloads),
            # All three passes can consume the same spilled zero test.
            (stack_forwards or selective_stack_forwards,
             lambda asm: fold_stack_forwards(asm, keep_compare_reads=selective_stack_forwards,
                                             keep_indirect_tests=selective_zero_test_reloads)),
            (stack_updates, lambda asm: fold_stack_updates(
                asm, keep_indirect_tests=selective_zero_test_reloads)),
            (fold_zero_test or selective_zero_test_reloads, lambda asm: fold_zero_test_reloads(
                asm, keep_indirect_tests=selective_zero_test_reloads)),
            (fold_dead_byte, fold_dead_byte_reloads),
            (fold_stack_hram, lambda asm: fold_stack_hram_reloads(asm, symbols or {})),
            (fold_transfer, fold_transfer_reloads),
            (fold_wram, lambda asm: fold_wram_reloads(asm, symbols or {})),
            (dead_wram_stores, lambda asm: fold_dead_wram_stores(asm, symbols or {})),
            (fold_registers or selective_register_reloads or assignment_register_reloads,
             lambda asm: fold_register_reloads(
                 asm, keep_transfer_copies=selective_register_reloads,
                 keep_assignment_copies=assignment_register_reloads)),
            (store_zero_tests, lambda asm: fold_store_zero_tests(
                asm, (symbols or {}) if fold_wram else {})),
            (drop_dead_saves, fold_dead_saves),
            (adjacent_stack_decrements, fold_adjacent_stack_decrements),
            (stack_register_tests, fold_stack_register_tests),
            (stack_call_saves, lambda asm: fold_stack_call_saves(asm, source)),
            (unsigned_word_limits, lambda asm: fold_unsigned_word_limits(asm, symbols or {}, source)),
            (register_layout, lambda asm: fold_register_layout(asm, source)),
            (private_reloads, lambda asm: fold_private_reloads(asm, source, symbols or {})),
        ]
        passes = [transform for enabled, transform in transforms if enabled]
        if driver == "lcc":
            run_exe("lcc.exe", ["-S", "-o", "unit.asm", *compiler_flags, "unit.c"], work)
            if not passes:
                run_exe("lcc.exe", ["-Wa-l", "-c", "-o", "unit.o", *compiler_flags, "unit.c"], work)
        elif driver == 'native':
            run_native('sdcpp', ['-Wall', '-lang-c++', '-DSDCC=1',
                       '-DSDCC_PORT=gbz80', '-DSDCC_PLAT=gb', '-DGB=1',
                       '-DGAMEBOY=1', '-DINT_16_BITS', '-D__LCC__',
                       'unit.c', 'unit.i'], work)
            run_native('sdcc', ['-mgbz80', *compiler_flags, '--c1mode',
                               'unit.i', 'unit.asm'], work)
        else:
            run_exe("sdcc.exe", ["-mgbz80", "-S", *compiler_flags, "unit.c"], work)
        asm_path = work / "unit.asm"
        source = ''
        if driver == 'native' and (fold_a or stack_call_saves or unsigned_word_limits
                                   or register_layout or private_reloads):
            source = (work / 'unit.i').read_text()
        for transform in passes:
            asm_path.write_text(transform(asm_path.read_text()))
        if driver != "lcc" or passes:
            if driver == 'native':
                # Compiler-generated runtime calls may lack .globl declarations.
                # Keep them relocatable; function_bytes still requires a mapping.
                run_native('as-gbz80', ['-g', '-l', '-o', 'unit.o', 'unit.asm'], work)
            else:
                run_exe("as-gbz80.exe", ["-l", "-o", "unit.o", "unit.asm"], work)
        if not (work / "unit.asm").is_file():
            raise SystemExit("error: sdcc produced no assembly")
        if not (work / "unit.lst").is_file():
            raise SystemExit("error: assembler produced no listing")
        return (
            (work / "unit.asm").read_text(errors="replace"),
            (work / "unit.lst").read_text(errors="replace"),
            (work / "unit.o").read_text(errors="replace"),
        )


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
    parser.add_argument("--flag", action="append", default=[], help="additional SDCC option; repeatable")
    parser.add_argument(
        "--driver", choices=("sdcc", "lcc", "native"), default="sdcc",
        help="compiler driver (lcc supplies the full GBDK build pipeline)",
    )
    parser.add_argument("--fold-dead-byte-reloads", action="store_true",
                        help="load A directly when both comparison paths overwrite the temporary")
    parser.add_argument("--fold-stack-hram-reloads", action="store_true",
                        help="reuse stack reads across stores to resolved HRAM symbols")
    parser.add_argument("--fold-transfer-reloads", action="store_true",
                        help="reuse saved registers, DE bases and stack bytes across byte transfers")
    parser.add_argument("--fold-guarded-hram-reloads", action="store_true",
                        help="reuse HRAM reads after comparisons only if HRAM variables "
                             "in the unit are nonvolatile and interrupt-private")
    parser.add_argument("--fold-indexed-hram-reloads", action="store_true",
                        help="reuse nonvolatile interrupt-private HRAM indices across "
                             "private stack spills disjoint from HRAM variables")
    parser.add_argument("--fold-indexed-stack-reloads", action="store_true",
                        help="reuse private nonvolatile stack bytes across indexed fixed WRAM stores")
    parser.add_argument("--fold-wram-reloads", action="store_true",
                        help="reuse register values after stores and tests only if all fixed WRAM symbols "
                             "in the unit are nonvolatile and interrupt-private")
    parser.add_argument("--fold-dead-wram-stores", action="store_true",
                        help="drop overwritten sums only for nonvolatile, interrupt-private fixed WRAM")
    parser.add_argument("--fold-register-reloads", action="store_true",
                        help="reuse byte literals and register copies in straight-line code")
    parser.add_argument("--fold-selective-register-reloads", action="store_true",
                        help="fold register reloads but keep A copies around indirect transfers")
    parser.add_argument("--fold-assignment-register-reloads", action="store_true",
                        help="fold register reloads but keep A staging for stores followed by a copy to E")
    parser.add_argument("--fold-dead-saves", action="store_true",
                        help="drop dead B/C saves and immediately overwritten accumulator results")
    parser.add_argument("--fold-local-reloads", action="store_true")
    parser.add_argument("--fold-cleanup-reloads", action="store_true",
                        help="forward private nonvolatile stack bytes after argument cleanup")
    parser.add_argument("--fold-stack-index-reloads", action="store_true",
                        help="reuse a private nonvolatile stack spill in A after DE setup")
    parser.add_argument("--fold-stack-forwards", action="store_true",
                        help="forward fresh private nonvolatile stack stores without pruning writes")
    parser.add_argument("--fold-selective-stack-forwards", action="store_true",
                        help="forward private nonvolatile stack spills but keep A rereads before immediate CP")
    parser.add_argument("--fold-stack-updates", action="store_true",
                        help="forward and prune stores to private nonvolatile stack slots")
    parser.add_argument("--fold-zero-test-reloads", action="store_true")
    parser.add_argument("--fold-selective-zero-test-reloads", action="store_true",
                        help="fold zero tests but retain stack tests of freshly spilled indirect reads")
    parser.add_argument("--fold-store-zero-tests", action="store_true",
                        help="reuse saved bytes in zero tests after stores. With --fold-wram-reloads "
                             "require fixed WRAM to remain accessible and private across pointer stores")
    parser.add_argument("--peep-file", action="append", type=Path, help="additional SDCC peephole rules")
    parser.add_argument("--fold-constant-stores", action="store_true",
                        help="reuse literal A values across straight-line DE stores")
    parser.add_argument("--fold-conditional-trampolines", action="store_true",
                        help="thread compiler-local conditional and word-comparison trampolines")
    parser.add_argument("--fold-relative-skip-trampolines", action="store_true",
                        help="thread only trampolines skipped by JR, retaining JP skips")
    parser.add_argument("--fold-adjacent-stack-decrements", action="store_true",
                        help="combine a stack store and decrement of the next byte")
    parser.add_argument("--fold-stack-register-tests", action="store_true",
                        help="test registers just spilled to private nonvolatile stack slots")
    parser.add_argument("--fold-stack-call-saves", action="store_true",
                        help="remove dead copies in native SDCC stack-ABI C functions")
    parser.add_argument("--fold-private-reloads", action="store_true")
    parser.add_argument("--fold-register-layout", action="store_true")
    parser.add_argument("--fold-unsigned-word-limits", action="store_true",
                        help="use ADD HL for unsigned register or fixed WRAM limits "
                             "when both paths discard the changed state")
    parser.add_argument("--fold-conditional-hl-reloads", action="store_true",
                        help="remove unchanged HL reloads after conditional comparisons")
    parser.add_argument("--fold-conditional-a-reloads", action="store_true",
                        help="remove unchanged register-to-A copies after comparisons")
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
    assembly, listing, rel = compile_listing(
        args.c, args.flag, args.driver, args.peep_file, args.fold_constant_stores,
        args.fold_conditional_trampolines, args.fold_conditional_hl_reloads,
        args.fold_conditional_a_reloads, args.fold_local_reloads,
        args.fold_zero_test_reloads, args.fold_dead_byte_reloads,
        args.fold_stack_hram_reloads, args.fold_transfer_reloads, args.fold_wram_reloads,
        args.fold_register_reloads, args.fold_dead_saves, args.fold_stack_updates,
        args.fold_stack_forwards, args.fold_cleanup_reloads, args.fold_stack_index_reloads,
        args.fold_dead_wram_stores, args.fold_selective_register_reloads,
        args.fold_selective_stack_forwards, args.fold_guarded_hram_reloads,
        args.fold_indexed_hram_reloads, args.fold_indexed_stack_reloads,
        args.fold_assignment_register_reloads, args.fold_selective_zero_test_reloads,
        args.fold_store_zero_tests, args.fold_relative_skip_trampolines,
        args.fold_adjacent_stack_decrements, args.fold_stack_register_tests,
        args.fold_stack_call_saves, args.fold_unsigned_word_limits, args.fold_register_layout, args.fold_private_reloads,
        symbols=dict(args.symbol))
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
