# R0004 — Test Assets

- `tests/machine/test_cpu_instruction_cycle.c` (repository root) —
  Host-Side Automated Validation for this Release. See
  `../specs/validation_strategy.md` for what it verifies and why.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — static architectural check enforcing the
  no-dynamic-allocation rule; it already covers `src/machine/`, so this
  Release adds no new checking logic to it.

Following the pattern established in R0001/R0002/R0003, the tooling
itself lives at the repository root; this folder only documents which
of it belongs to this Release.
