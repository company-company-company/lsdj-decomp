# Bank 5 third bounded native diagnostic

## Selected function

`TableInputFlag` is a complete ordinary nonbanked function at bank-local
`$4930–$4966` (55 bytes), absent from `tools/match/functions.json`. It takes
one byte argument and returns one byte in the native `e` return register.

The audited oracle truth table is:

| Input | Result |
| ---: | ---: |
| `$04` | `$01` |
| `$0a` | `!(wTableCol == 2)` |
| otherwise | `$00` |

The draft is [luna_bank5_third.c](../tools/match/candidates/luna_bank5_third.c).
The scoped native configuration is
[luna-bank5-third-investigations.json](../tools/match/luna-bank5-third-investigations.json).
It uses only native `--nogcse` and the existing conditional-trampoline fold;
no new peephole or global manifest entry was added.

## Diagnostic

The earlier direct early-return trial used the wrong `$0a` polarity and compiled
to 45 bytes versus the 55-byte target;
its report is [TableInputFlag-tksi2zsl/report.txt](../build/diagnostics/TableInputFlag-tksi2zsl/report.txt).

A common-result-variable trial compiled to 42 bytes with more control-flow
groups and was not preserved; its report is
[TableInputFlag-82ytfkfb/report.txt](../build/diagnostics/TableInputFlag-82ytfkfb/report.txt).
A branch-inverted variant also compiled to 42 bytes and was not preserved:
[TableInputFlag-7vig6zah/report.txt](../build/diagnostics/TableInputFlag-7vig6zah/report.txt).

The corrected switch trial compiles to 56 bytes versus the 55-byte target, with
one remaining instruction difference: an extra `xor a,a` before the ROM's
`or a,c` at `$4958`. Its report is
[TableInputFlag-fewz7qyh/report.txt](../build/diagnostics/TableInputFlag-fewz7qyh/report.txt).
This corrected source shape is now preserved. The result is diagnostic
evidence only, not an acceptance claim.

With the existing `tools/match/screen.peep` selected, the corrected switch
diagnoses exact at 55 bytes with zero instruction-edit groups:
[TableInputFlag-6zpbzlte/report.txt](../build/diagnostics/TableInputFlag-6zpbzlte/report.txt).
The peephole was not edited; global registration remains outside this task.
