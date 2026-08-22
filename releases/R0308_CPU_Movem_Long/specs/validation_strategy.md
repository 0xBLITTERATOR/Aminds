# R0308 — Validation Strategy

## Pre-Test-File Sanity Checks

Two standalone debug programs were run before the full test file was
written, mirroring R0306's/R0307's own established discipline:

1. A read-direction AI-form transfer of a full 32-bit value —
   confirmed correct on the first attempt.
2. A write-direction PD-form transfer, verifying the full 32-bit
   value reassembles correctly when the two split 16-bit writes are
   read back as one unit — confirmed correct on the first attempt.

## Host-Side Automated Validation

`tests/machine/test_cpu_movem_long.c` (47 checks across 18 test
functions):

- Read direction: full 32-bit value transfer via the AI form (two
  registers, confirming no truncation), postincrement's own 4-byte-
  per-register scaling, one basic correctness test each for DI/IX/AW/
  AL/PCDI/PCIX.
- Write direction: full 32-bit value transfer via the AI form, one
  basic correctness test each for DI/IX/AW/AL.
- Predecrement: the full value reassembling correctly from the two
  split writes; the write ORDER proven directly (an invalid boundary
  placed at exactly the low word's own address, with the high word's
  own address left independently valid, confirming the high word's
  own slot was never touched); the reversed bit order re-confirmed at
  a second data point (two registers, not just one, to rule out a
  coincidental match).
- Misdecode regression: against MOVEM.W's own rows (both directions)
  and EXT.L's own real opcode.
- Determinism across two identical instances, including memory
  contents.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (72 test executables including
`test_cpu_movem_long` itself), confirming no prior Release's behavior
changed.
