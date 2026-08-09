# R0002 — Test Assets

- `tests/machine/test_machine_skeleton.c` (repository root) — Host-Side
  Automated Validation for this Release. See
  `../specs/validation_strategy.md` for what it verifies and why.
- `tests/check_no_dynamic_allocation.sh` (repository root) — static
  architectural check enforcing the no-dynamic-allocation rule.

Following the pattern established in R0001, the tooling itself lives at
the repository root; this folder only documents which of it belongs to
this Release.
