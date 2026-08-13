# Technical Specification — Validation Strategy
Release: R0066_CPU_Add_Predecrement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 22 new tests, 49
new checks, 742 total checks in this suite), covering:

- basic sum
- **the decrement-before-access ordering, dedicated test**: distinct
  poison values placed at the ORIGINAL and NEW (decremented)
  addresses, confirming the NEW address's own value is fetched and the
  ORIGINAL address's own poison is never read — mirroring MOVE's own
  R0033 test discipline
- full isolation (`poison_registers`)
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- A7-as-source-address in both privilege modes, confirming usp/ssp
  themselves decrement
- a read-failure test (address register untouched — re-confirming, not
  assuming, the same invariant postincrement already follows)
- misdecode regression against ADD.L (An),Dn (R0059), ADD.L (An)+,Dn
  (R0063), ADD.L Dn,Dn (R0010), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming both `pc`
  advances by `2*N` and the address register decrements by `4*N`,
  reading a DIFFERENT (decremented) address each time

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the EIGHTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 4668
across all twenty suites (742 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0066 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0066 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read32` unchanged, already existing since
R0004.

## The property requiring hand-verification beyond automated testing

That the failure invariant (address register untouched on a failed
read) matches postincrement's own convention, rather than a
structurally different one, was confirmed by direct inspection of
`handle_add_l_pd_dn`'s own body — the decremented address is computed
into a local variable, and `write_address_register` is called only
after the read succeeds, mirroring `handle_move_l_pd_dn`'s own already-
proven shape exactly.

## No test-authoring bugs this time

All 22 new tests passed on the first full build/test run.
