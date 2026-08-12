# R0051 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0050 each
  extended, joint ownership). 42 new tests, 80 new checks (1711 total
  checks in file), 21 tests x 2 sizes. New `move_b_al_opcode(dst)` /
  `move_w_al_opcode(dst)` helpers (mirroring `move_l_al_opcode(dst)`'s
  own no-source-field shape from R0049). A SEVEN-sibling non-collision
  proof per size confirms R0027's plain-indirect, R0031's
  postincrement, R0035's predecrement, R0039's displacement, R0043's
  indexed, and R0047's Absolute Short byte/word rows all remain
  unaffected — the project's first seven-sibling check — see the
  parent Release Document, Section 2, and
  `../specs/move_al_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0050)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the two new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
