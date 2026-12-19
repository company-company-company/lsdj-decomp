"""Conservative constant-A reuse for SDCC's DE byte-store sequences.

This is a reconstruction of a missing compiler optimization, not a claim
about the original toolchain. Never infer values across control flow, memory
reads, unknown instructions, or assembler directives.
"""
import re


def fold_constant_stores(assembly: str) -> str:
    result = []
    accumulator = None
    for line in assembly.splitlines(keepends=True):
        instruction = line.split(';', 1)[0].strip().lower()
        if not instruction:
            result.append(line)
            continue
        literal = re.fullmatch(r'ld\s+a,\s*#(0x[0-9a-f]+|[0-9]+)', instruction)
        if literal:
            text = literal.group(1)
            value = int(text, 16 if text.startswith('0x') else 10)
            if value == accumulator:
                continue
            accumulator = value
        # INC DE advances the store pointer without touching A or flags.
        elif not (re.fullmatch(r'inc\s+de', instruction) or
                  re.fullmatch(r'ld\s+\(de\),\s*a', instruction) or
                  re.fullmatch(r'ld\s+de,\s*#\S+', instruction)):
            accumulator = None
        result.append(line)
    return ''.join(result)
