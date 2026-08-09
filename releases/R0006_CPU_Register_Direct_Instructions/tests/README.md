# R0006 — Test Assets

- `tests/machine/test_cpu_clr.c`, `test_cpu_not.c`, `test_cpu_swap.c`
  (repository root, new) — Host-Side Automated Validation for this
  Release, one file per instruction. See
  `../specs/validation_strategy.md` for what each verifies and why.
- `tests/machine/test_cpu_instruction_cycle.c` and `test_cpu_moveq.c`
  (repository root, R0004/R0005) — deliberately **not** modified by
  this Release. Both continuing to pass unmodified, with zero-line
  `git diff`s, is the regression proof that the three new dispatch
  table rows don't disturb NOP's or MOVEQ's behavior.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Following the pattern established in R0001-R0005, the tooling itself
lives at the repository root; this folder only documents which of it
belongs to this Release.
