# Post-length bank-3 bounded drafts

The bounded selection is
`GetInstrType4`. The following three named labels are dispatcher blocks, not
complete callable C functions: they jump to the shared continuation at
`$6AE8` and have no own prologue/return.

| Function | Start | End (inclusive) | Size | Source shape |
| --- | ---: | ---: | ---: | --- |
| `GetInstrType4` | `$53DE` | `$541E` | 65 (`$41`) | Read byte 0, mask type; for type 1 + field 9 + nonzero byte-9 predicate call `SetInstrLen2`, otherwise far-call bank 1 target `$546E`; clear `wInstrEditLatch`. |
| `InstrParamKit` | `$6725` | `$6733` | 15 (`$0F`) | Dispatcher block: kit select/name draw, then jump to shared continuation; not a complete function. |
| `InstrParamByte1Hi` | `$6734` | `$67AC` | 121 (`$79`) | Dispatcher block: byte-1 `$60` mapping/display/write, then jump to shared continuation; not a complete function. |
| `InstrParamByte7Lo` | `$67AD` | `$67EC` | 64 (`$40`) | Dispatcher block: byte-7 low-bit mapping/write/draw, then jump to shared continuation; not a complete function. |

`GetInstrType4` extern map: `ReadCurInstrByte` `$0AE2`, `InstrByte9IsZero`
`$4105`, `SetInstrLen2` `$441A`, and `FarCall` `$179A` with bank `1`, target
`$546E`; `wInstrField` is `$C427` and
`wInstrEditLatch` is `$C906`.

The native `--nogcse` probe compiled 75 bytes versus the 65-byte ROM function.
The actual differences were one extra `ld a,c` before the first type compare;
two compiler-generated local `jr`/`jp` trampoline pairs before the field and
predicate checks; and a `ld hl,$546e; push hl` materialization instead of the
ROM's `ld c,$6e; ld b,$54; push bc`. The first raw difference was CPU `$53ED`.

The parameter handlers jump to `InstrParamTableSet2.ret01` at `$6AE8` after
their visible work; they are recorded as blocks only and have no C bodies.

The subsequent named CloneInstrTable callback, existing highlight peephole,
and conditional-trampoline folding produced exactly 65 bytes. Main reviewed
and accepted this routine in the 86-function full-ROM gate.
