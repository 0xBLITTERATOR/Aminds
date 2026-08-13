# Technical Specification — Validation Strategy
Release: R0078_CPU_Add_Absolute_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 19 new tests, 37
new checks, 1695 total checks in this suite), covering:

- basic sum, NO sign-extension (a directed test using a 32-bit value
  with its own top bit set — `0x00000080` — distinguishing this from
  Absolute Short's own sign-extension finding), zero-address
- full isolation, including confirming every A register, including A7
  (usp/ssp), is completely untouched
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- TWO distinct failure-point tests: the address-word read failing, and
  the effective-address read failing after the address word already
  succeeded (pc NOT advanced in either case) — confirming the
  two-fallible-read count, not three
- misdecode regression against R0075's own `.W` sibling (same opmode,
  different sub-mode), R0059's own plain-indirect row, `ADD.L Dn,Dn`
  (R0010), and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `6*N`

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TWENTIETH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5621
across all twenty suites (1695 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0078 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0078 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read32` unchanged, already existing since
R0008.

## The property requiring hand-verification beyond automated testing

That a single `am_memory_read32` call correctly reconstructs the
32-bit absolute address from two consecutive big-endian extension
words — with no separate word-order assembly step — was confirmed by
direct inspection of MOVE's own already-frozen `handle_move_l_al_dn`
(R0049) handler body, rather than assumed to transfer merely because
both are "Absolute Long."

## One test-authoring bug this time

`test_add_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged`
initially used address `0x000003FC` for the effective-address failure,
reasoning "+4 exceeds Memory's own 1024-byte range" — but `0x3FC`
through `0x3FF` are all valid addresses, so the read actually
succeeded. Fixed by using `0x00000400` instead. Full detail in the
Release Document's own Section 9 and `../docs/README.md`.
