# R0046 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0045 each
  extended, joint ownership). 21 new tests, 42 new checks (1385 total
  checks in file). New `move_l_dn_aw_opcode(src)` helper (dedicated -
  this instruction has no destination-register field at all, mirroring
  `move_l_aw_opcode(dst)`'s own no-source-field shape from R0045).
  Dedicated coverage for: sign-extension re-verified on the write side
  via directed failure, the zero-address case, source register left
  unchanged, and two independently fallible Memory operations (the
  second now a WRITE). A FIVE-sibling non-collision proof on the WRITE
  side confirms R0026's plain-indirect, R0030's postincrement, R0034's
  predecrement, R0038's displacement write, and R0042's indexed write
  rows all remain unaffected — see the parent Release Document,
  Section 2, and `../specs/move_dn_aw_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0045)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row and its own register-free address computation
  don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
