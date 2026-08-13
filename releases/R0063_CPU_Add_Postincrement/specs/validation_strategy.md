# Technical Specification — Validation Strategy
Release: R0063_CPU_Add_Postincrement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 22 new tests, 49
new checks, 453 total checks in this suite), covering:

- basic sum, address register incremented by exactly 4 AFTER the read
- a DEDICATED test proving the read happens BEFORE the increment
  (different values planted at the pre- and post-increment addresses)
- full isolation (`poison_registers`)
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors
  C
- system byte unaffected
- A7-as-base in both user and supervisor mode, confirming usp/ssp
  themselves are incremented
- ONE failure-point test (the source read failing, confirming the
  address register is NOT incremented on failure)
- misdecode regression against ADD.L (An),Dn, ADD.L Dn,Dn, and
  ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming both `pc`
  advances by `2*N` and the address register advances by `4*N`, with
  D0 accumulating from four DIFFERENT Memory addresses

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the fifth consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 4379
across all twenty suites (453 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0063 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0063 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 58th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read32` unchanged,
already existing since R0004.

## The property requiring hand-verification beyond automated testing

That `write_address_register` composes correctly with ADD's own CCR
computation at a genuinely new (ADD's own) call site was confirmed by
direct inspection of the resulting handler body — the address
increment and the CCR computation never interact except through the
shared `am_status_t` control flow (increment only happens after a
successful read; CCR is computed from the fetched value regardless of
the increment).

## No test-authoring bugs this time

All 22 new tests passed on the first full build/test run.
