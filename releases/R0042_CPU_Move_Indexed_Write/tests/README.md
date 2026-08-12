# R0042 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0041 each
  extended, joint ownership). 55 new checks (1089 total). New
  `move_l_dn_ix_opcode()` helper (reuses R0041's own `ix_extension_
  word()` builder unchanged). Reapplies R0041's own index-size
  directed-contrast tests and 8-bit-displacement sign-extension on the
  write side, and A7-as-index coverage at both privilege modes. A
  FOUR-sibling non-collision proof confirms R0026's plain-indirect,
  R0030's postincrement, R0034's predecrement, and R0038's
  displacement `.L` write rows all remain unaffected — the write-
  direction mirror of R0041's own read-direction proof — see the
  parent Release Document, Section 2, and
  `../specs/move_dn_ix_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0041)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
