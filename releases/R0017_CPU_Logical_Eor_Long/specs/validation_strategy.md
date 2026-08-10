# Technical Specification — Validation Strategy
Release: R0017_CPU_Logical_Eor_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` (new file, new mnemonic, 39 checks) —
same dependency-free `[PASS]`/`[FAIL]` style, with the role-reversal
risk given the most prominent placement (first two tests, not buried
among the standard coverage):

- **`test_eor_writes_to_ea_register_not_dn_register`** and
  **`test_eor_field_order_is_not_accidentally_symmetric`** - the two
  tests this Release exists to prove correct. Manually traced by hand
  during Gate 4 (not just run): confirmed that swapping
  `reg_src`/`reg_dst` in the handler would make both tests fail, so
  they are real discriminators, not incidentally-passing checks.
- basic XOR value correctness, `Dn` (source) unchanged, register-field
  extraction both directions (adapted for the reversed roles), full
  isolation (`poison_registers`) - only the `<ea>` register may
  change, never the `Dn` one
- same-register (`Dn` field == `<ea>` field) - always exactly zero,
  stated as a different underlying reason than SUB.L's own
- N/Z at result boundaries; V and C unconditionally cleared (single
  test, no boundary matrix - same as AND.L/OR.L, R0016); X unaffected,
  both starting states; system byte unaffected
- misdecode regressions: a CMPA.L-shaped opcode (opmode `111`) and a
  CMPM.L-shaped opcode (EOR's own opmode `110`, but `<ea>` mode fixed
  at the `001` marker) are both rejected, not misdecoded
- determinism / repeated-execution reproducibility

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All fourteen prior test files require **zero source edits** - verified
via `git diff --stat` showing no changes, **including
`test_cpu_cmp.c`**: confirmed (not merely assumed, per
`logical_eor_semantics.md`'s correction of R0016's own framing) that
this Release's opcode (`0xB180`, opmode `110`) does not touch
`test_cpu_cmp.c`'s `0xB100` regression (opmode `100`, EOR.B's future
territory).

Total: 819 checks passing across all fifteen suites (780 pre-existing
+ 39 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0017 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 15th consecutive Release.

## The one property requiring hand-verification beyond automated
testing

Per this Release's own Verification plan, `reg_src`/`reg_dst`'s role
assignment in `handle_eor_l_dn_dn` was traced by hand against
`test_eor_writes_to_ea_register_not_dn_register`'s assertions during
Gate 4, confirming the test would fail (not silently pass) if the
roles were swapped - the same "don't just trust that it compiles and
passes" discipline applied to boundary-matrix hand-verification in
every arithmetic Release (R0006, R0010-R0015), applied here to a
role-assignment correctness property instead of a numeric one.
