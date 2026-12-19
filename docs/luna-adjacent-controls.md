# Bank 3 adjacent control

Reviewed C for the complete function beginning at `$5128`, using
the original ROM and carved assembly as the instruction oracle. Main accepted
all 89 bytes in the 107-function full-ROM gate.

## Function boundary

| Function | Start | End | Size |
| --- | ---: | ---: | ---: |
| `SetInstrType` | `$5128` | `$5180` | `$59` (89 bytes) |

`InstrFieldIncLo` begins at `$5181`; it is outside this bounded draft.

## External-symbol address map

Addresses are bank-local unless marked RAM.

| Symbol | Address | Use |
| --- | ---: | --- |
| `InstrFieldCounts` | bank `$03:$40f4` | field count by instrument type: 16, 15, 18, 13 |
| `WriteCurrentInstrByte` | bank `$03:$4000` | write selected type to instrument byte zero |
| `FarCall` | bank `$00:$179a` | call banked redraw target |
| `UiDrawTextHw` | bank `$01:$6cd7` | redraw text/UI hardware after type change |
| `KitSelectEnsure` | bank `$03:$50df` | repair kit fields after selecting type 2 |
| `DrawInstrumentScreen` | bank `$03:$4de7` | redraw instrument screen |
| `wButtonsSame` / `ButtonsSame` | RAM `$c408` | suppress repeated input |
| `wInstrField` / `InstrField` | RAM `$c427` | clamp current field to the new type’s range |

## Inferred semantics

`SetInstrType(type)` returns immediately if buttons are unchanged. Otherwise it
loads the field count for `type`, clamps `wInstrField` to `count - 1`, writes
`type` to instrument byte zero, calls bank 1 `$6cd7`, repairs kit fields when
`type == 2`, and redraws the instrument screen.

The `$516a` call preserves the ROM’s word-address FarCall ABI: the target
address `$6cd7` is prepared in BC, copied to HL, pushed as a word, and bank
`$01` is pushed as a byte before calling `FarCall`. It is therefore represented
as `FarCall(1, (unsigned int)UiDrawTextHw)`, retaining the word-address ABI.

The accepted source keeps the field-count table volatile, assigns the local
selected type after the repeated-input guard, and uses a tested local-store
forwarding rule when forming the table pointer. That preserves the original
one-byte frame and register allocation. No target bytes are embedded in C.

## Uncertainties

- `type` is inferred as the single byte argument from the `$5133` stack load
  and the indexed `InstrFieldCounts` access.
- The ROM does not call `KitSelectEnsure` until after the banked redraw returns;
  the draft preserves that ordering.
- `InstrFieldCounts` is a bank-3 data symbol at `$40f4`, not a callable helper;
  no helper boundary is introduced.
