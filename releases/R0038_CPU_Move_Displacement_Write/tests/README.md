# R0038 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0037 each
  extended, joint ownership). 44 new checks (814 total). New
  `move_l_dn_di_opcode()` helper. Reapplies R0037's own sign-extension
  and two-word `pc` advancement on the WRITE side, and its own two-
  step-fallible-operation discipline with the second step now a WRITE
  (confirmed via full `memcmp` on both `cpu` and `memory`). A THIRD
  non-collision proof confirms R0026's plain-indirect, R0030's
  postincrement, and R0034's predecrement `.L` write rows all remain
  unaffected — the second three-sibling check in this project — see
  the parent Release Document, Section 2, and
  `../specs/move_dn_di_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0037)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
