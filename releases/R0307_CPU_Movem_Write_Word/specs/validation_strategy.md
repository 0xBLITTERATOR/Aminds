# R0307 — Validation Strategy

## Pre-Test-File Sanity Checks

Two standalone debug programs were run before the full test file was
written:

1. An AI-form transfer, confirming the ascending-order write mechanism
   and truncation-to-low-word behavior — passed on the first attempt.
2. A PD-form transfer, which initially produced an unexpected result
   traced to the debug script's OWN setup error (A7's default User-
   mode aliasing to `usp`, not `ssp`, since `am_cpu_init` zeroes `sr`).
   Corrected by setting Supervisor mode explicitly in the debug
   script, then re-run to confirm: bit 0 processed first maps to
   register index 15 (A7), bit 15 processed second maps to register
   index 0 (D0), exactly matching the reversed-bit-order derivation.

Only after both mechanisms were independently confirmed correct was
the full 39-check test file written.

## Host-Side Automated Validation

`tests/machine/test_cpu_movem_write.c` (39 checks across 14 test
functions):

- Ascending-order forms: full AI coverage (bit order, low-word
  truncation, zero CCR effect, register-list-read failure leaving
  cpu/memory unchanged, mid-loop failure leaving earlier writes
  committed), plus one basic correctness test each for DI/IX/AW/AL.
- Predecrement: reversed bit order (verified by inspecting which
  value lands at which address, not merely asserting a final state),
  decrement-before-write ordering (verified by confirming the value
  lands at `An-2`, not `An`), the addressing-register-included-in-
  its-own-list edge case (verified the register's own ORIGINAL value
  is written), and the commit-only-on-full-success `An` policy
  (verified via an address-underflow-triggered failure).
- Misdecode regression: against EXT.W's own real opcode and the read
  direction's own AI/PI rows.
- Determinism across two identical instances, including memory
  contents.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (71 test executables including
`test_cpu_movem_write` itself), confirming no prior Release's
behavior changed.
