# R0009 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended, not
  forked**. Owned jointly by R0008 (MOVE.L Dn,Dn, 29 checks) and
  R0009 (MOVE.B/W Dn,Dn, 65 new checks) — one file per mnemonic,
  matching the precedent `test_cpu_ext.c` set for EXT.W/EXT.L (R0007).
  R0008's own test functions remain textually present and unmodified
  in logic; see the parent Release Document, Section 9, for why this
  is a planned addition, not a regression-discipline exception.
- `tests/machine/test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`,
  `test_cpu_clr.c`, `test_cpu_not.c`, `test_cpu_swap.c`,
  `test_cpu_ext.c` (repository root, R0004-R0007) — deliberately
  **not** modified. All six continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that MOVE.B/W's new
  dispatch table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
