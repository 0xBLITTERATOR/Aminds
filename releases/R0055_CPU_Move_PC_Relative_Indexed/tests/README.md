# R0055 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0054 each
  extended, joint ownership). 32 new tests (1975 total checks in
  file). New `move_l_pcix_opcode(dst)` helper (dedicated — this
  instruction has no source-register field at all, mirroring
  `move_l_pcdi_opcode(dst)`'s own shape from R0053), reusing R0041's
  own `ix_extension_word` helper unchanged. Dedicated coverage for:
  proving the effective-address base is EXACTLY `pc+2` (not `pc`, not
  `pc+4`), data/address-register index at both W and L size (with
  R0041's own directed-failure contrast idiom), positive/negative
  8-bit displacement, A7-as-index in both privilege modes, and two
  independently fallible Memory operations. A NINE-sibling non-
  collision proof confirms R0025's plain-indirect, R0029's
  postincrement, R0033's predecrement, R0037's displacement, R0041's
  indexed, R0045's Absolute Short, R0049's Absolute Long, and R0053's
  PC-relative Displacement rows all remain unaffected — the project's
  first nine-sibling check — see the parent Release Document, Section
  2, and `../specs/move_pcix_dn_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0054)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
