# R0033 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0032 each
  extended, joint ownership). 35 new checks (544 total). New
  `move_l_pd_opcode()` helper. The decrement-before-access ordering is
  proven directly by
  `test_move_l_pd_dn_fetches_from_new_decremented_address_not_original`
  using distinct poison values at the original and new addresses;
  non-collision is proven against BOTH prior sibling rows via
  `test_move_l_pd_dn_does_not_misdecode_plain_indirect_shape` (R0025)
  and `test_move_l_pd_dn_does_not_misdecode_postincrement_shape`
  (R0029); the failure-path test deliberately exercises the overflow-
  wraparound branch of `am_memory_read32`'s own bounds check, not the
  ordinary too-high-address branch every prior Release's own failure
  test used — see the parent Release Document, Section 2, and
  `../specs/move_pd_dn_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0032)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
