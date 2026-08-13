# Technical Specification — Validation Strategy
Release: R0065_CPU_Add_Postincrement_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 92 new tests, 189
new checks, 693 total checks in this suite), covering four new groups
(`ADD.B (An)+,Dn`, `ADD.W (An)+,Dn`, `ADD.B Dn,(An)+`, `ADD.W
Dn,(An)+`), each with:

- basic sum, destination upper-bits preservation (read direction) or
  sum written to Memory at the pre-increment address (write direction)
- address register incremented by the correct amount for a NORMAL
  (non-A7) register
- a dedicated read-before-incrementing / read-modify-write ordering
  test
- full isolation (`poison_registers`)
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- **the A7 byte-size postincrement exception, re-confirmed for ADD for
  the first time**: dedicated `..._uses_usp_for_a7_in_user_mode_and_
  increments_by_two` / `..._uses_ssp_for_a7_in_supervisor_mode_and_
  increments_by_two` tests at BYTE size (both directions), confirming
  usp/ssp advance by 2, not 1 — contrasted directly against the normal
  +1 in each group's own `targets_correct_registers_only` test; WORD
  size confirms the ordinary +2 with no exception framing needed
- a read-failure test (address register untouched); the write
  direction adds the same "read succeeds implies write succeeds in
  this project's own flat Memory model" documented confirmation R0064
  already established
- misdecode regression against the OTHER three siblings within this
  Release's own new opmode/ea-mode space, R0061's/R0062's own byte/
  word plain-indirect rows, R0063's/R0064's own `.L` postincrement
  rows, and ADDA's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `2*N`, the address register advances by the correct amount `*N`, and
  (read direction only) the accumulator behavior reading four
  DIFFERENT addresses, mirroring R0063's own `.L`-size test structure

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the SEVENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 4619
across all twenty suites (693 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0065 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0065 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read8`/`read16`/`write8`/`write16`
unchanged, all already existing since R0027/R0028.

## The property requiring hand-verification beyond automated testing

That `postincrement_byte_amount` (R0031, file-local to `am_cpu.c`) is
genuinely reusable unchanged at a new (ADD's own) call site — for both
a pure-read handler and, for the first time, a read-modify-write
handler — was confirmed by direct inspection of both new byte-sized
handler bodies against MOVE's own already-established byte-size
postincrement handlers.

## Test-authoring bugs caught this time (self-caught during Gate 4, not
production bugs)

Three, all fixed before this validation report was written: (1)/(2)
both byte and word `repeated_n_times_is_reproducible` READ-direction
tests initially wrote the fixed source value to a SINGLE Memory
address rather than to four separate addresses spaced by the actual
postincrement amount — since the address genuinely advances each
iteration even in the read direction, the second through fourth reads
landed on uninitialized (zero) Memory, breaking the expected
accumulator total; fixed by writing to `AN0 + i*size` for each of the
four iterations, mirroring R0063's own `.L`-size test structure
exactly (a lesson that was available in the Precedent Library but not
applied fresh to the narrower sizes). (3) `test_add_b_dn_pi_does_not_
misdecode_pi_dn_shape` asserted the WRONG post-increment amount for
the OTHER (read-direction) handler under test (`0x104` instead of the
correct byte-sized `0x101`) — a copy-paste artifact from the `.L`-size
version of the same test; fixed by correcting the expected value.
