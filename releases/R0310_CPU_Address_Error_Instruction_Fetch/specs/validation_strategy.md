# R0310 — Validation Strategy

## Pre-Test-File Sanity Check

A standalone debug program was run before the full test file was
written, exercising the live trigger end-to-end (an odd `pc` reaching
`am_cpu_execute_instruction`) and verifying every field of the pushed
Group-0 frame individually — all matched expectations exactly on the
first attempt.

## Immediate Full-Regression Check Before Writing New Tests

Because this Release's own change touches `am_cpu_execute_
instruction`'s own single central choke point (every instruction in
the entire codebase flows through it), the full `verify` target was
run IMMEDIATELY after the implementation change — before writing any
new test — specifically to surface any pre-existing test that
happened to rely on odd-`pc` behavior tolerating what real hardware
would reject. This surfaced exactly two failures, both in
`test_cpu_addx_subx.c`.

## Proactive Whole-Suite Scan

Rather than assume only the two surfaced failures existed, a
proactive script scanned every `tests/machine/*.c` file for `cpu.pc =
0x...` assignments with an odd value. This found exactly three
occurrences total: the two already-surfaced failures, plus one in
`test_cpu_exception.c` that calls `am_cpu_raise_exception` directly
(bypassing `am_cpu_execute_instruction` entirely), confirmed to
require no change.

## Corrections

`test_cpu_addx_subx.c`'s own `test_subx_b_preserves_upper_bits` and
`test_subx_w_preserves_upper_bits` each placed their own opcode at an
arbitrary odd `pc` (`0x141`/`0x143`) — a choice that was harmless
before this Release (no alignment checking existed) but is no longer,
since real MC68000 hardware would also reject an odd-`pc` instruction
fetch. Corrected by moving both to the nearest even address
(`0x140`/`0x142`), preserving each test's own actual intent.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error.c` (26 checks across 11 test
functions):

- Direct primitive tests: the full Group-0 frame verified field-by-
  field at the correct offsets; the status word's own bit encoding
  for both a read/instruction combination and a write/data
  combination; Supervisor set and Trace cleared; the disclosed non-
  atomic push-failure policy (verified via an underflowing `ssp`).
- Live-trigger tests (via `am_cpu_execute_instruction`): the trap
  fires before any opcode read is attempted (proven by deliberately
  leaving no opcode at the target address — if the fetch had been
  attempted, it would decode as a different, real instruction rather
  than trapping); the fault address in the pushed frame matches the
  odd `pc` exactly; the function code reflects Supervisor vs. User
  mode; the status word correctly marks read+instruction; an EVEN
  `pc` is completely unaffected (normal execution, no Supervisor
  forcing); determinism across two identical instances including
  memory contents.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run (after both
corrections): zero `[FAIL]` lines across the entire suite (74 test
executables including `test_cpu_address_error` itself), confirming no
prior Release's behavior changed beyond the two intentional, disclosed
corrections.
