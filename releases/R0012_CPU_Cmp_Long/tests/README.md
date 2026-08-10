# R0012 — Test Assets

- `tests/machine/test_cpu_cmp.c` (repository root) — **new file**, new
  mnemonic. 41 checks. The register-unchanged assertions come first
  and are the most prominent tests (the defining new property: CMP.L
  computes a result and never stores it), followed by the V/C
  independence boundary matrix (reused operand patterns from
  `test_cpu_sub.c`, independently re-verified), the X-unaffected tests
  (contrasted with SUB.L's X-mirrors-C), system-byte isolation, four
  misdecode regressions, determinism and repeatability.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c` (repository
  root, R0002-R0011) — deliberately **not** modified. All eleven
  continuing to pass unmodified, with zero-line `git diff`s, is the
  regression proof that CMP.L's new dispatch table row doesn't disturb
  any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
