# R0302 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_mulu_muls.c` (34 checks):

- MULU.W: basic multiplication, unsigned operand interpretation
  (`0xFFFF` treated as 65535, not -1), the widest-magnitude unsigned
  operand pair (`0xFFFF * 0xFFFF`) confirming V/C stay cleared, only
  the low word of each operand participating (upper-word poison
  discarded), N/Z correctness, X unaffected, full register isolation,
  misdecode regression (against AND and MULS), determinism.
- MULS.W: basic multiplication, signed operand interpretation
  (`0xFFFF` treated as -1), two-negative-operands producing a positive
  result, the widest-magnitude signed operand pair (`0x8000 * 0x8000`)
  confirming V/C stay cleared, X unaffected, misdecode regression
  (against MULU), determinism.

## Canary-Opcode Correction Verification

`test_cpu_and.c`'s 49 sites using `OPCODE_AND_OPMODE_011_SHAPE` are
corrected as part of this Release's own scope (not a separate
correction pass) — each site now asserts the real `MULU.W D0,D0`
result (`AM_OK`, `D0 == 0`, `Z` set, `pc` advanced by 2) in place of
the old `AM_ERROR_OPCODE_NOT_IMPLEMENTED` assertion. Verified via a
full rebuild and standalone run of `test_cpu_and`, confirming zero
`[FAIL]` lines.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (71 test executables including
`test_cpu_mulu_muls` itself), confirming no prior Release's behavior
changed beyond the intentional `test_cpu_and.c` correction.
