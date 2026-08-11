# R0031 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0030 each
  extended, joint ownership). 68 new checks (433 total). New
  `move_b_pi_opcode()`/`move_w_pi_opcode()` helpers. THE A7 BYTE-SIZE
  EXCEPTION is given dedicated, explicit coverage:
  `test_move_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_
  two` and `..._uses_ssp_for_a7_in_supervisor_mode_and_increments_by_
  two` both assert the exact `+2` increment, contrasted directly
  against `test_move_b_pi_dn_fetches_from_original_address_and_
  increments_by_one_after` and `test_move_b_pi_dn_targets_correct_
  registers_only`, both of which use a non-A7 register and assert the
  ordinary `+1` — see the parent Release Document, Section 2, and
  `../specs/move_pi_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0030)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table rows and the new A7-exception helper don't
  disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
