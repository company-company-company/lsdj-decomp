"""Fold an unchanged HL reload on a conditional branch's fallthrough path.

The intervening load into A, comparison, and conditional jump preserve HL.
An intervening numeric label is allowed only if its definition is its sole
occurrence in the entire assembly. No other instructions are skipped.
"""
from collections import Counter
import re


def fold_conditional_hl_reloads(assembly: str) -> str:
    lines = assembly.splitlines(keepends=True)
    code = [(i, re.sub(r'\s+', ' ', line.split(';', 1)[0].strip()))
            for i, line in enumerate(lines) if line.split(';', 1)[0].strip()]
    occurrences = Counter(int(n) for _, op in code for n in re.findall(r'(\d+)\$', op))
    for position in range(len(code) - 4):
        window = code[position:position + 6]
        first = re.fullmatch(r'ld hl,(#.+)', window[0][1])
        if not first or window[1][1] != 'ld a,(hl)':
            continue
        if not re.fullmatch(r'cp (?:a,)?#\S+', window[2][1]):
            # Register comparisons and self-OR also leave HL untouched.
            # Require a fixed address for these forms.
            if (not re.fullmatch(r'or (?:a,)?a|cp (?:a,)?[abcdehl]', window[2][1])
                    or not re.fullmatch(r'#(?:_\w+(?: \+ 0)?|0x[0-9a-fA-F]{4})', first[1])):
                continue
        if not re.fullmatch(r'jp (nz|z|nc|c),\s*\d+\$', window[3][1]):
            continue
        reload_at = 4
        label = re.fullmatch(r'(\d+)\$:', window[4][1])
        if label:
            if len(window) != 6:
                continue
            if occurrences[int(label[1])] != 1:
                continue
            reload_at = 5
        if window[reload_at][1] == window[0][1]:
            lines[window[reload_at][0]] = ''
    return ''.join(lines)
