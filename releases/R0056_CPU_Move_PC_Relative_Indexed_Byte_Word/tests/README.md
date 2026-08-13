# R0056 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0055 each
  extended, joint ownership). 64 new tests (2087 total checks in
  file). New `move_b_pcix_opcode(dst)`/`move_w_pcix_opcode(dst)`
  helpers, mirroring `move_b_pcdi_opcode`/`move_w_pcdi_opcode`'s own
  shape from R0054, reusing R0041's own `ix_extension_word` helper
  unchanged. Dedicated coverage for: proving the effective-address
  base is EXACTLY `pc+2`, data/address-register index at both W and L
  size (with R0041's own directed-failure contrast idiom), positive/
  negative 8-bit displacement, A7-as-index in both privilege modes,
  and two independently fallible Memory operations, at each size. A
  NINE-sibling non-collision proof against the byte/word-READ sibling
  set confirms R0027's plain-indirect, R0031's postincrement, R0035's
  predecrement, R0039's displacement, R0043's indexed, R0047's
  Absolute Short, R0051's Absolute Long, and R0054's PC-relative
  Displacement rows all remain unaffected — the project's first
  nine-sibling check at this level — see the parent Release Document,
  Section 2, and `../specs/move_pcix_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0055)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
