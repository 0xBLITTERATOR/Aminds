# R0005 — Test Assets

- `tests/machine/test_cpu_moveq.c` (repository root, new) — Host-Side
  Automated Validation for this Release. See
  `../specs/validation_strategy.md` for what it verifies and why.
- `tests/machine/test_cpu_instruction_cycle.c` (repository root,
  R0004) — deliberately **not** modified by this Release. Its
  continuing to pass unmodified, with a zero-line `git diff`, is the
  regression proof that the opcode dispatch table (ADR-0007) preserves
  NOP's exact behavior.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Following the pattern established in R0001-R0004, the tooling itself
lives at the repository root; this folder only documents which of it
belongs to this Release.
