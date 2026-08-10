# R0010 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **new file**, new
  mnemonic (unlike R0009's extension of `test_cpu_move.c`). 50 checks
  covering basic arithmetic, register-field extraction, the
  same-register doubling case, N/Z boundaries, the V/C independence
  boundary matrix, X mirroring C, system-byte isolation, three
  misdecode regressions, determinism and repeatability.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c` (repository root, R0002-R0009) — deliberately
  **not** modified. All nine continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that ADD.L's new
  dispatch table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
