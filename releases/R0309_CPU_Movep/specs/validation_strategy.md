# R0309 — Validation Strategy

## Pre-Test-File Sanity Check

A standalone debug program was run before the full test file was
written, covering both the read-direction word-size form (confirming
the partial-register-preserve behavior directly) and the write-
direction long-size form (confirming all four bytes assemble/
transfer most-significant-first) — both mechanisms confirmed correct
on the first attempt.

## Host-Side Automated Validation

`tests/machine/test_cpu_movep.c` (33 checks across 13 test functions):

- Read direction `.W`: interleaved-byte assembly, upper-word
  preservation, signed-displacement handling, read-failure leaving
  cpu/memory unchanged, zero CCR effect.
- Read direction `.L`: four-byte assembly replacing the entire
  register.
- Write direction `.W`: interleaved-byte write order (high byte
  first), write-failure leaving cpu/memory unchanged, the disclosed
  non-atomic mid-transfer failure policy (verified via a targeted
  boundary test).
- Write direction `.L`: four-byte write, most-significant-first.
- Register isolation, misdecode regression (against the other three
  MOVEP forms and ORI.B's own opcode), determinism including memory
  contents.

## Self-Caught Test-Setup Bug

The first draft of `test_movep_w_re_mid_transfer_failure_leaves_
earlier_byte_committed` placed the addressing register directly at
the intended boundary address while the test's own displacement
extension word was still non-zero from a copy-paste of an earlier
test, shifting the actual effective address away from the intended
boundary by 16 bytes. Caught on the first test run (exactly the
expected single check failed) and corrected by zeroing the
displacement for that specific test.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (73 test executables including
`test_cpu_movep` itself), confirming no prior Release's behavior
changed.
