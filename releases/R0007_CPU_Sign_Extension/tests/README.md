# R0007 — Test Assets

- `tests/machine/test_cpu_ext.c` (repository root, new) — Host-Side
  Automated Validation for EXT.W and EXT.L, one combined file for both
  forms. See `../specs/validation_strategy.md`.
- `tests/machine/test_cpu_swap.c` (repository root, R0006) —
  **intentionally modified** by this Release, not zero-diff. Its
  EXT-misdecode test asserted EXT was unimplemented; that assumption
  is invalidated by this Release's own purpose. See the Release
  Document, Section 9.
- `tests/machine/test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`,
  `test_cpu_clr.c`, `test_cpu_not.c` (repository root, R0004-R0006) —
  deliberately **not** modified. All four continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  EXT's two new dispatch table rows don't disturb unrelated
  instructions.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Following the pattern established in R0001-R0006, the tooling itself
lives at the repository root; this folder only documents which of it
belongs to this Release.
