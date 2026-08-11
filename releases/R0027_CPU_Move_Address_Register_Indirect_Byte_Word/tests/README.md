# R0027 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, R0009/R0025/R0026 each extended,
  joint ownership). 60 new checks (220 total). New
  `move_b_ai_opcode()`/`move_w_ai_opcode()` helpers and
  `OPCODE_MOVE_B_AN_DIRECT_SHAPE`/`OPCODE_MOVE_W_AN_DIRECT_SHAPE`
  regression constants. Dedicated user-mode/supervisor-mode A7 tests
  at both sizes, and dedicated "preserves destination upper bits"
  tests at both sizes (the two-sided partial-width write idiom,
  R0009's own, combined here for the first time with a Memory-sourced
  value) — see the parent Release Document, Section 2, and
  `../specs/move_ai_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0026)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof
  that the new table rows and the new Memory primitives don't disturb
  any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
