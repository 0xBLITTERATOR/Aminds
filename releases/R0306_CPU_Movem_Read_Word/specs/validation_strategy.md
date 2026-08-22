# R0306 — Validation Strategy

## Pre-Test-File Sanity Check

Learning directly from R0305's own address-range-bug lesson, the core
mechanism was verified via a standalone debug program (compiled
directly against the freshly-built library) BEFORE the full test file
was written: a three-register transfer (D0, D2, A1) via the AI form,
confirming the register-list bit order, sign-extension, and `pc`
advancement were all correct on the very first attempt. Only after
this confirmation did the full 40-check test file get written.

## Host-Side Automated Validation

`tests/machine/test_cpu_movem.c` (40 checks across 16 test
functions):

- Core mechanism: register-list bit order (verified directly via a
  multi-register transfer where the order is observable), sign-
  extension to 32 bits, an empty register list as a genuine no-op
  across every register, zero CCR effect (even loading a zero value).
- Disclosed non-atomic failure policy: a register-list-word read
  failure leaves `cpu`/`memory` completely unchanged (the "before any
  transfer begins" case); a mid-loop failure on the SECOND register
  (isolated via a boundary-address test placing the second register's
  own word exactly at the 1024-byte Memory limit) leaves the FIRST
  register's own already-transferred value intact, confirms `pc` is
  NOT advanced, and confirms the source addressing register is
  unaffected.
- Postincrement: `An` advances by exactly `2 * (count of transferred
  registers)`, confirmed with a three-register transfer; a dedicated
  test confirms `An` is NOT updated at all if the transfer fails
  partway through (the update commits only after full success).
- One basic correctness test per remaining addressing form (DI, IX,
  AW, AL, PCDI, PCIX), confirming address computation (including the
  `pc+4` PC-relative base for PCDI/PCIX) and `pc` advancement.
- Misdecode regression: against EXT.W's own real opcode (`0x4880`,
  the value an earlier unverified guess almost used) and PEA's own
  opcode.
- Determinism across two identical instances.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (70 test executables including
`test_cpu_movem` itself), confirming no prior Release's behavior
changed. One shell-quoting bug (an unescaped literal parenthesis in
this Release's own new `COMMAND ... echo` string) was caught on the
first full `verify` attempt and fixed before the suite passed cleanly.
