# R0028 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, R0009/R0025/R0026/R0027 each
  extended, joint ownership). 74 new checks (294 total). New
  `move_b_dn_ai_opcode()`/`move_w_dn_ai_opcode()` helpers and
  `OPCODE_MOVE_B_AI_AI_SHAPE`/`OPCODE_MOVE_W_AI_AI_SHAPE` regression
  constants. Dedicated user-mode/supervisor-mode A7 tests at both
  sizes and write-failure atomicity tests covering both `cpu` and
  `memory` at both sizes — see the parent Release Document, Section 2,
  and `../specs/move_dn_ai_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0027)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
