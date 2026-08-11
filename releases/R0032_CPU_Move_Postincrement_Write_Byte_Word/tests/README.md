# R0032 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0031 each
  extended, joint ownership). 76 new checks (509 total). New
  `move_b_dn_pi_opcode()`/`move_w_dn_pi_opcode()` helpers. The A7
  byte-size exception is given the same dedicated, contrast-based
  coverage R0031 established, now on the write-back side:
  `test_move_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_
  two` and `..._uses_ssp_for_a7_in_supervisor_mode_and_increments_by_
  two` both assert the exact `+2` increment, directly contrasted
  against `test_move_b_dn_pi_targets_correct_registers_and_memory_
  only`'s own non-A7 register asserting the ordinary `+1` — see the
  parent Release Document, Section 2, and
  `../specs/move_dn_pi_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0031)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
