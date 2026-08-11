# R0030 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025/R0026/R0027/R0028/
  R0029 each extended, joint ownership). 38 new checks (365 total).
  New `move_l_dn_pi_opcode()` helper. Dedicated user-mode/supervisor-
  mode A7 tests covering both the read (current address) and write-
  back (incremented address) sides, a write-failure test requiring
  BOTH `cpu`-and-`memory` atomicity AND non-increment-on-failure
  simultaneously, and a non-collision proof against R0026's own
  already-real `MOVE.L Dn,(An)` opcode — see the parent Release
  Document, Section 2, and `../specs/move_dn_pi_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0029)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
