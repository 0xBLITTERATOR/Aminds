# R0024 — Test Assets

- `tests/machine/test_cpu_dbcc.c` (repository root) — **new file**,
  covering all sixteen DBcc mnemonics in one file (mirroring R0021's
  and R0023's own bundling: sixteen mnemonics, one shared mechanism).
  27 `CHECK` call sites; one of them (`run_truth_table`'s own)
  executes 256 times across the sixteen exhaustive per-condition truth
  tables; a dedicated classic-loop test traces a self-referential
  `DBRA D0` across three real executions. See the parent Release
  Document, Section 2, and `../specs/dbcc_semantics.md`.
- `tests/machine/test_cpu_scc.c` (repository root) — **corrected in
  place**: `OPCODE_DBT_SHAPE` (`0x50C8`), proactively created in
  R0023, is now DBT's own real opcode - the test asserts the real
  effect instead of `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_cmp.c`, `test_cpu_and.c`, `test_cpu_or.c`,
  `test_cpu_eor.c`, `test_cpu_bra.c`, `test_cpu_bcc.c`,
  `test_cpu_bsr_rts.c` (repository root, R0002-R0022) — deliberately
  **not** modified. All eighteen continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that the sixteen new
  table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
