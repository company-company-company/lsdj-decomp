# Bank $03 audit (LSDj 9.4.2)

Read-only classification audit of bank $03. This note records only bounded
ranges that are confidently data but are still decoded/presented as code in
`src/bank03.asm`. It is not a whole-ROM completion metric. The old label-seeded
trace denominator is not used here.

## Classification findings

| CPU range (half-open) | Bytes | Classification | Evidence |
| --- | ---: | --- | --- |
| `$7A7B–$7AB5` | 58 | NUL-terminated option-name string pool: ` ON`, `ATK`, ` ON`, `ATK`, ` 1`, `SAFE`, ` ON`, `OFF`, ` ON`, `OFF`, `ALL`, `0.5`, `FREE` | `symbols/bank03.sym:8` names `InstrOptionNames` and describes the strings; `src/bank03.asm:2891–2967` passes `$7A7B`, `$7A7F`, `$7A83`, `$7A87` to `DrawString`; `src/bank03.asm:6916–6967` shows printable/NUL-delimited strings decoded as SM83 instructions, ending before the `$FF` fill at `$7AB5`. |

The `$66F5–$6725` object is intentionally excluded from the non-code count:
it is an executable 16-entry dispatch object. The handler at `$66EE–$66F4`
computes an entry address and executes `jp hl`; each 3-byte entry is therefore
an actual `JP` instruction executed by the program, not pointer data merely
because it is table-shaped. See `symbols/bank03.sym:7` and
`src/bank03.asm:4024–4034`.

Audited true-string data: **1 range**, **58 bytes**. This withdraws the prior
106-byte non-code claim. The string-pool range is recorded for main-agent
review; no metadata or source classification was changed here.

## Scope and non-findings

`tools/carve_clean.py` already lists seven bank-$03 manual ranges
(`$4015–$40F8`, `$433B–$436D`, `$459A–$45A7`, `$49E4–$49E7`,
`$4AB4–$4ACF`, `$4DCB–$4DD7`, `$4FC4–$4FDC`). The corresponding source
regions are already emitted as `db`, so they are not outstanding findings and
are excluded from the counts above.

`tools/global_trace.py` is absent in this checkout; the available
`tools/coverage.py` documents the bank-aware trace and explicitly describes
unreached bytes as potentially data, padding, or computed-jump code. No trace,
compiler, regeneration, or comparison command was run for this audit.
