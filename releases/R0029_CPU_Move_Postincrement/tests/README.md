# R0029 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, R0009/R0025/R0026/R0027/R0028 each
  extended, joint ownership). 33 new checks (327 total). New
  `move_l_pi_opcode()` helper. Dedicated user-mode/supervisor-mode A7
  tests covering the WRITE-BACK side of aliasing
  (`test_move_l_pi_dn_uses_usp_for_a7_in_user_mode`,
  `..._uses_ssp_for_a7_in_supervisor_mode`), a dedicated order-of-
  operations test using distinct poison values at the pre- and post-
  increment addresses, and a dedicated non-collision proof against
  R0025's own already-real `MOVE.L (An),Dn` opcode
  (`test_move_l_pi_dn_does_not_misdecode_plain_indirect_shape`) — see
  the parent Release Document, Section 2, and
  `../specs/move_pi_dn_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0028)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table row and the new `write_address_register` helper
  don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
