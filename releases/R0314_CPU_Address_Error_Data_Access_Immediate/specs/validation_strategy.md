# R0314 — Validation Strategy

## Reused Script, No New Correctness Check Needed

The conversion script was already proven correct at R0312 (scratch-
copy diff review) and reused unchanged at R0313. R0314 re-runs the
same unchanged script against five new handler-name prefixes
(`handle_addi_`, `handle_subi_`, `handle_andi_`, `handle_ori_`,
`handle_eori_`) in one pass - 70 functions, 140 call sites, matching
the pre-computed inventory exactly.

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_immediate.c` (19 checks across
8 test functions):

- Read-modify-write traps for all five mnemonics (ADDI.W/.L, SUBI.W/
  .L, ANDI.W, ORI.L, EORI.W) at an odd destination address, confirmed
  to fire before any Memory byte is written.
- A dedicated DI-form test (`ANDI.W #imm,(d16,An)`) confirming BOTH
  extension words (immediate at `pc+2`, ea displacement at `pc+4`)
  are read normally before the computed destination address traps,
  with the fault-address field matching the computed address.
- Even-address non-interference (the sum is computed and written
  correctly, `pc` advances normally).

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (78 test executables including
`test_cpu_address_error_immediate` itself).
