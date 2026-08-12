# R0049 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0048 each
  extended, joint ownership). 21 new tests (1588 total checks in
  file). New `move_l_al_opcode(dst)` helper (dedicated — this
  instruction has no source-register field at all, mirroring
  `move_l_aw_opcode(dst)`'s own shape from R0045). Dedicated coverage
  for: confirming no sign-extension occurs (contrasted against
  R0045-R0048's own directed-failure tests), the zero-address case,
  and two independently fallible Memory operations. A SIX-sibling
  non-collision proof confirms R0025's plain-indirect, R0029's
  postincrement, R0033's predecrement, R0037's displacement, R0041's
  indexed, and R0045's Absolute Short rows all remain unaffected — the
  project's first six-sibling check — see the parent Release Document,
  Section 2, and `../specs/move_al_dn_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0048)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
