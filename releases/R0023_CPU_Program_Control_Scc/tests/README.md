# R0023 — Test Assets

- `tests/machine/test_cpu_scc.c` (repository root) — **new file**,
  covering all sixteen Scc mnemonics in one file (mirroring R0021's
  own Bcc bundling: sixteen mnemonics, one shared mechanism). 20
  `CHECK` call sites; one of them (`run_truth_table`'s own) executes
  256 times across the sixteen exhaustive per-condition truth tables.
  This is the exact test that caught the Release's own `MASK`-
  derivation bug (two wrong attempts before the correct value) - see
  the parent Release Document, Section 2, and
  `../specs/scc_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_cmp.c`, `test_cpu_and.c`, `test_cpu_or.c`,
  `test_cpu_eor.c`, `test_cpu_bra.c`, `test_cpu_bcc.c`,
  `test_cpu_bsr_rts.c` (repository root, R0002-R0022) — deliberately
  **not** modified. All seventeen continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that the sixteen new
  table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
