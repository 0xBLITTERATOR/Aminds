# R0034 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0033 each
  extended, joint ownership). 38 new checks (582 total). New
  `move_l_dn_pd_opcode()` helper. Decrement-before-access is proven on
  the write side by `test_move_l_dn_pd_stores_to_new_decremented_
  address_not_original` (poison value at the original address
  confirmed untouched); non-collision is proven against BOTH prior
  sibling write-direction rows via `test_move_l_dn_pd_does_not_
  misdecode_plain_indirect_shape` (R0026) and `test_move_l_dn_pd_does_
  not_misdecode_postincrement_shape` (R0030); the failure-path test
  reuses R0033's own overflow-wraparound address shape, not the
  simpler too-high-address shape earlier Releases used — see the
  parent Release Document, Section 2, and
  `../specs/move_dn_pd_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0033)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
