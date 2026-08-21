# Technical Specification — Validation Strategy
Release: R0228_CPU_Subq_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_subq.c` extended with 51 new checks (94 total)
- same dependency-free `[PASS]`/`[FAIL]` style as every prior suite:

- returns OK, advances PC by 2, no extension words, at both sizes;
- basic difference correctness AND stale-upper-bits preservation (24
  bits for byte, 16 bits for word);
- the quick-data field's "0 means 8" encoding rule, at both sizes;
- register-field extraction/isolation (`poison_registers`) - caught
  and fixed a test-authoring bug here during Gate 4 (see
  `subq_semantics_bw.md`): the expected value must reflect the
  NARROW-WIDTH wraparound, not a full 32-bit subtraction;
- N/Z at result-sign/zero boundaries, at each width's own sign bit;
- V boundary facts at each width plus the re-confirmed "V and C never
  both set" sweep, at each width's own tightest negative-destination
  boundary;
- X mirrors C, at both sizes;
- system byte unaffected, at both sizes;
- misdecode regressions: a SUBQ-to-An-shaped BYTE opcode (reserved/
  illegal) does NOT match; the genuine SUBQ-to-An WORD form does NOT
  match;
- a size-field discrimination test confirming SUBQ.B/W/L each touch
  only their own width;
- determinism / repeated-execution reproducibility, at both sizes;
- TWO updated regressions in `test_cpu_subq.c` (planned): the R0227
  opcodes `0x5100`/`0x5140` now assert SUBQ.B's/SUBQ.W's own real
  effect.

`tests/machine/test_cpu_addq.c` — TWO ADDITIONAL updated regressions
(the second correction this Release makes, caught by the full
`verify` target rather than anticipated at Gate 0): the R0226 opcodes
`0x5300`/`0x5340` (SUBQ.B/W-shaped, defined there to prove ADDQ's own
mask doesn't misdecode SUBQ) now also assert SUBQ.B's/SUBQ.W's own
real effect.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

Every pre-R0228 test file requires **zero source edits** EXCEPT
`test_cpu_subq.c` (extended in place) and `test_cpu_addq.c` (two
tests updated in place) - both planned, Gate-discovered corrections,
verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0228 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.

## Boundary-value hand verification

The byte/word V/C reachability arguments in `subq_semantics_bw.md`
were independently re-derived by hand during Gate 4, then proven
programmatically by the two new boundary-sweep regression tests, one
per size.
