# R0026 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, R0009 extended, and R0025
  extended again, joint ownership). 35 new checks (160 total). New
  `move_l_dn_ai_opcode()` helper and `OPCODE_MOVE_L_AI_AI_SHAPE`
  regression constant. Dedicated user-mode/supervisor-mode A7 tests on
  the destination side
  (`test_move_l_dn_ai_uses_usp_for_a7_in_user_mode`,
  `..._uses_ssp_for_a7_in_supervisor_mode`) and a write-failure
  atomicity test covering both `cpu` and `memory`
  (`test_move_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_
  unchanged`) — see the parent Release Document, Section 2, and
  `../specs/move_dn_ai_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0025)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
