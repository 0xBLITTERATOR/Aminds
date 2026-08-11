# R0035 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0034 each
  extended, joint ownership). 72 new checks (654 total). New
  `move_b_pd_opcode()`/`move_w_pd_opcode()` helpers. THE A7 BYTE-SIZE
  PREDECREMENT EXCEPTION is given dedicated, explicit coverage:
  `test_move_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_
  two` and `..._uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_
  two` both assert the exact `-2` decrement, contrasted directly
  against `test_move_b_pd_dn_fetches_from_new_decremented_address_
  not_original` and `test_move_b_pd_dn_targets_correct_registers_
  only`, both of which use a non-A7 register and assert the ordinary
  `-1`. Dual non-collision proofs at each size confirm both R0027's
  own plain-indirect and R0031's own postincrement opcodes remain
  unaffected — see the parent Release Document, Section 2, and
  `../specs/move_pd_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0034)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table rows and the new A7-exception helper don't
  disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
