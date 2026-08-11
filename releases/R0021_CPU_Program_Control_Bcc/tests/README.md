# R0021 — Test Assets

- `tests/machine/test_cpu_bcc.c` (repository root) — **new file**,
  covering all fourteen conditional Bcc mnemonics in one file
  (mirroring R0016's own AND+OR bundling: fourteen mnemonics, one
  shared mechanism). 25 `CHECK` call sites; one of them
  (`run_truth_table`'s own) executes 224 times across the fourteen
  exhaustive per-condition truth tables. See the parent Release
  Document, Section 2, and `../specs/bcc_semantics.md`.
- `tests/machine/test_cpu_bra.c` (repository root) — **corrected in
  place**, the session's second planned "own regression opcode now
  real" correction (after R0018's EOR.B/`test_cpu_cmp.c` cross-
  mnemonic case): `OPCODE_BCC_LOWEST_SHAPE` (`0x6200`) and
  `OPCODE_BCC_HIGHEST_SHAPE` (`0x6F00`) were R0020's own proactively-
  created "not yet implemented" regression opcodes, explicitly
  predicted in R0020's own comments to become real once this Release
  landed. Both tests keep their names and constants; their bodies now
  assert BHI's and BLE's own real effects. Net check-count unchanged
  (28 total, same as R0020's own freeze).
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_cmp.c`, `test_cpu_and.c`, `test_cpu_or.c`,
  `test_cpu_eor.c` (repository root, R0002-R0019) — deliberately
  **not** modified. All fifteen continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that the fourteen new
  table rows and the new shared helper don't disturb any unrelated
  instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
