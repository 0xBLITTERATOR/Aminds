# Technical Specification — Validation Strategy
Release: R0227_CPU_Subq_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_subq.c` (new file, new mnemonic, 43 checks) —
same dependency-free `[PASS]`/`[FAIL]` style as every prior suite:

- returns OK, advances PC by 2, no extension words;
- basic difference correctness;
- the quick-data field's "0 means 8" encoding rule;
- register-field extraction/isolation (`poison_registers`);
- N/Z at result-sign/zero boundaries;
- V boundary facts: overflow (very-negative destination minus small
  positive quick data, V=1/C=0), borrow-no-overflow (small destination
  minus larger quick data, V=0/C=1), ordinary case (V=0/C=0) — THREE
  reachable rows, mirroring ADDQ.L's own reachability shape;
- **the "V and C never both set" boundary sweep**, at the negative-
  destination boundary (`0x80000000`-`0x8000000F`) — the symmetric
  counterpart to ADDQ.L's own R0225 sweep;
- X mirrors C, both when set and when cleared;
- system byte unaffected;
- misdecode regressions: a SUBQ-to-An-shaped opcode does NOT match
  (with a full-state `memcmp` proving zero side effects on rejection);
  SUBQ.B/SUBQ.W-shaped opcodes do NOT match; a SUBQ.L `<ea>`-shaped
  opcode does NOT match;
- a dedicated non-collision regression confirming ADDQ.L's own
  pre-existing real opcode still decodes correctly alongside SUBQ's
  new table row (proving the two mnemonics' rows coexist without
  shadowing);
- determinism / repeated-execution reproducibility.

NULL/uninitialized-argument handling not duplicated — already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

Every pre-R0227 test file requires **zero source edits** EXCEPT
`test_cpu_addq.c`, which has ONE test updated in place (its premise
invalidated by SUBQ.L becoming real) — a planned, Gate-4-caught
correction, the same pattern R0013's own correction to
`test_cpu_add.c` followed. Verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0227 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.

## Boundary-value hand verification

The V/C reachability argument in `subq_semantics.md` (that V and C can
never both be set) was independently re-derived by hand during Gate 4,
then proven programmatically by
`test_subq_l_v_and_c_are_never_both_set`, which sweeps the full
boundary rather than relying on a single example.
