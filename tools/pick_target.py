#!/usr/bin/env python3
"""List the next opaque ROM ranges worth investigating.

This does not call raw bytes code. It reports `db` ranges which have not been
explicitly classified as data, ordered by size. A human or an evidence-backed
control-flow trace still has to decide what each range contains.
"""
import argparse
import glob
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
DATA = re.compile(r"^; CLASSIFIED DATA: \$([0-9a-f]+)\.\.\$([0-9a-f]+)")
CARVED = re.compile(r"^; ---- \$([0-9a-f]{4})\.\.\$([0-9a-f]{4}), disassembled ----$")


def subtract(ranges, cuts):
    for cut_lo, cut_hi in cuts:
        out = []
        for lo, hi in ranges:
            if cut_hi <= lo or hi <= cut_lo:
                out.append((lo, hi))
            else:
                if lo < cut_lo:
                    out.append((lo, cut_lo))
                if cut_hi < hi:
                    out.append((cut_hi, hi))
        ranges = out
    return ranges


def raw_ranges(path, bank):
    source = open(path).read()
    if re.search(r"^Kit\d+::$", source, re.MULTILINE):
        return []
    lines = source.splitlines()
    base = 0 if bank == 0 else 0x4000
    address = base
    raw = []
    classified = []
    for line in lines:
        match = DATA.match(line)
        if match:
            classified.append((int(match.group(1), 16), int(match.group(2), 16) + 1))
            continue
        match = CARVED.match(line)
        if match:
            address = int(match.group(2), 16) + 1
            continue
        if line.startswith("    db "):
            count = len(line[7:].split(","))
            raw.append((address, address + count))
            address += count
    merged = []
    for lo, hi in raw:
        if merged and merged[-1][1] == lo:
            merged[-1] = (merged[-1][0], hi)
        else:
            merged.append((lo, hi))
    return subtract(merged, classified)


def control_targets(path):
    """Direct control-flow operands in already-disassembled source."""
    targets = []
    pattern = re.compile(r"^\s+(?:call|jp)(?:\s+[a-z]+,)?\s+\$([0-9a-f]{4})$")
    for line in open(path):
        match = pattern.match(line)
        if match:
            targets.append(int(match.group(1), 16))
    return targets


parser = argparse.ArgumentParser()
parser.add_argument("--bank", type=lambda value: int(value, 0))
parser.add_argument("--limit", type=int, default=20)
args = parser.parse_args()

targets = []
for path in sorted(glob.glob(os.path.join(ROOT, "src", "bank*.asm"))):
    bank = int(os.path.basename(path)[4:6], 16)
    if args.bank is not None and bank != args.bank:
        continue
    xrefs = control_targets(path)
    for lo, hi in raw_ranges(path, bank):
        refs = sum(lo <= target < hi for target in xrefs)
        targets.append((refs, hi - lo, bank, lo, hi))

targets.sort(reverse=True)
print(f"{'bank':>4}  {'range':>13}  {'bytes':>7}  {'exec refs':>9}")
for refs, size, bank, lo, hi in targets[:args.limit]:
    print(f"{bank:02x}    ${lo:04x}..${hi - 1:04x}  {size:7d}  {refs:9d}")
