# R0008 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root, new) — Host-Side
  Automated Validation for MOVE.L Dn,Dn. See
  `../specs/validation_strategy.md`.
- `tests/machine/test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`,
  `test_cpu_clr.c`, `test_cpu_not.c`, `test_cpu_swap.c`,
  `test_cpu_ext.c` (repository root, R0004-R0007) — deliberately
  **not** modified. All six continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that MOVE.L's new
  dispatch table row doesn't disturb any prior instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Following the pattern established in R0001-R0007, the tooling itself
lives at the repository root; this folder only documents which of it
belongs to this Release.
