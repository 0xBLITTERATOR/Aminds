# R0048 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0047 each
  extended, joint ownership). 42 new tests, 82 new checks (1547 total
  checks in file), 21 tests x 2 sizes. New `move_b_dn_aw_opcode(src)` /
  `move_w_dn_aw_opcode(src)` helpers (mirroring `move_l_dn_aw_opcode
  (src)`'s own no-destination-field shape from R0046). A FIVE-sibling
  non-collision proof per size confirms R0028's plain-indirect,
  R0032's postincrement, R0036's predecrement, R0040's displacement,
  and R0044's indexed rows all remain unaffected — the FOURTH distinct
  sibling set used across Absolute Short's own four Releases (R0045
  `.L`-read, R0046 `.L`-write, R0047 byte/word-read, R0048 byte/word-
  write) — see the parent Release Document, Section 2, and
  `../specs/move_dn_aw_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0047)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the two new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
