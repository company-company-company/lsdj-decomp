# Bank 6 next helpers

Selected post-`$4ba7` complete helpers absent from accepted and private
manifests:

- `ChainDrawWaveform`, `$4ba7–$4c54`, 174 bytes.
- `ChainWriteWaveB`, `$4f42–$4fa8`, 103 bytes.

Both have ordinary stack arguments and complete loop/return boundaries. Drafts
and the private native manifest are owned by this task. Native evidence is
recorded below; no acceptance claim is made.

## Diagnostics

`ChainDrawWaveform` baseline: `build/diagnostics/ChainDrawWaveform-52eltztk`,
84 compiled bytes vs 174 target, 12 groups. A `for`-loop shape produced the
same 84-byte/12-group result: `ChainDrawWaveform-7lqx63fp`. The baseline was
restored.

`ChainWriteWaveB` baseline: `build/diagnostics/ChainWriteWaveB-v1vuue5k`,
58 compiled bytes vs 103 target, 10 groups. After auditing the complete
assembly, the draft was corrected to include the initial `ChainWriteCursorPair`,
two phrase-note reads, two `AccessWaveFrame` calls, and final `ChainWriteWaveA`.
That corrected baseline is `build/diagnostics/ChainWriteWaveB-flvbpe2b`:
106 bytes, 12 groups.

Further source trials:

- Pre-decrement/increment loop form: `ChainWriteWaveB-zyh5xv31`, 109 bytes,
  12 groups.
- Complemented second note: `ChainWriteWaveB-dvp_2omr`, 110 bytes, 12 groups.

The corrected baseline is retained as best. Existing `screen.peep` and fold
settings only were used; these are diagnostic results, not acceptance claims.

## Parameter/lifetime trials

The target's five-byte local frame materializes a 16-bit pointer pair and a
one-byte loop state. Four source-shape trials were run:

- Pointer-typed base: `ChainWriteWaveB-m1246td_`, 114 bytes, 11 groups.
- `typedef unsigned int U16` base: `ChainWriteWaveB-tot6o5tz`, 106 bytes,
  12 groups (same shape as the corrected baseline).
- Named local `uint16` pointer copies: `ChainWriteWaveB-98i2ih22`, 112 bytes,
  11 groups.
- Named local byte pointers: `ChainWriteWaveB-kv_sd3zh`, 131 bytes, 11 groups.

Restored the corrected `unsigned int base` source as best. No shared manifest,
transform, or peephole was changed.
