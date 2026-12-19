#!/usr/bin/env python3
"""Find the 9.4.2 address of every external symbol a C function refers to.

Each reference is a relocation in the object file. The ROM holds the linked
value at that site, so `ROM word - addend` is the symbol's address. A symbol
referenced only through one byte of its address cannot be derived this way and
is reported. Addresses are checked for agreement across the whole inventory by
test_symbols.py; a symbol must have one address wherever it is used.
"""
from __future__ import annotations

import re
import tempfile
from pathlib import Path

import match_function as mf
import model

UNRESOLVED = re.compile(r"unresolved external relocation '(\w+)' at function offset \$([0-9A-F]+)")


def derive(source: Path, func: str, offset: int, rom: bytes, bin_dir: Path,
           include_dirs=(), known: dict[str, int] | None = None, compiled=None):
    """Return (symbols, code, names whose address is only partly visible)."""
    if compiled is None:
        with tempfile.TemporaryDirectory() as tmp:
            compiled = model.compile_function(Path(tmp), bin_dir, source, func, include_dirs)
    _, listing, rel = compiled
    start, _ = mf.function_bounds(listing, func)
    base = mf.logical_address(offset) - start
    symbols: dict[str, int] = {}
    sites: dict[str, int] = {}
    while True:
        try:
            code = mf.function_bytes(listing, func, rel, base, symbols)
            break
        except SystemExit as error:
            found = UNRESOLVED.search(str(error))
            if not found:
                raise
            name, site = found.group(1).lstrip('_'), int(found.group(2), 16)
            if name in symbols:
                raise
            symbols[name] = 0
            sites[name] = site
    byte_only = []
    for name, site in sites.items():
        probe = mf.function_bytes(listing, func, rel, base, symbols)
        addend = probe[site] | probe[site + 1] << 8
        # A word site changes by the symbol's value; a byte site changes one byte.
        symbols[name] = 0x1234
        moved = mf.function_bytes(listing, func, rel, base, symbols)
        changed = [i for i in range(len(probe)) if probe[i] != moved[i] and site <= i < site + 2]
        if len(changed) == 2 or (moved[site] | moved[site + 1] << 8) == (addend + 0x1234) & 0xffff:
            value = (rom[offset + site] | rom[offset + site + 1] << 8) - addend
            symbols[name] = value & 0xffff
        else:
            # Only single bytes of the address appear. Find which sites carry
            # the low byte and which the high byte, and read each from the ROM.
            symbols[name] = 0
            zero = mf.function_bytes(listing, func, rel, base, symbols)
            symbols[name] = 0x0001
            low_sites = [i for i, (x, y) in enumerate(zip(zero, mf.function_bytes(
                listing, func, rel, base, symbols))) if x != y]
            symbols[name] = 0x0100
            high_sites = [i for i, (x, y) in enumerate(zip(zero, mf.function_bytes(
                listing, func, rel, base, symbols))) if x != y and i not in low_sites]
            fallback = (known or {}).get(name)
            lows = {(rom[offset + i] - zero[i]) & 0xff for i in low_sites}
            highs = {(rom[offset + i] - zero[i]) & 0xff for i in high_sites}
            if len(lows) == 1 and len(highs) == 1:
                symbols[name] = next(iter(highs)) << 8 | next(iter(lows))
            elif len(lows) == 1 and not highs and fallback is not None:
                symbols[name] = fallback & 0xff00 | next(iter(lows))
                byte_only.append(name)
            elif len(highs) == 1 and not lows and fallback is not None:
                symbols[name] = next(iter(highs)) << 8 | fallback & 0xff
                byte_only.append(name)
            elif len(lows) == 1 and not highs:
                symbols[name] = 0xff00 | next(iter(lows))   # hardware or HRAM byte access
                byte_only.append(name)
            else:
                symbols[name] = fallback or 0
                byte_only.append(name)
    return symbols, mf.function_bytes(listing, func, rel, base, symbols), byte_only
