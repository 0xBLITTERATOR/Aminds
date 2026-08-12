# R0045 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0044 each
  extended, joint ownership). 21 new tests (1343 total checks). New
  `move_l_aw_opcode(dst)` helper (dedicated — this instruction has no
  source-register field at all, so unlike every prior addressing-mode
  helper it takes only a destination register). Dedicated coverage
  for: sign-extension via directed failure (extension word `0x8000`
  must produce an out-of-range address and a failed read, proving
  sign- rather than zero-extension), the zero-address case, and two
  independently fallible Memory accesses. A FIVE-sibling non-collision
  proof confirms R0025's plain-indirect, R0029's postincrement,
  R0033's predecrement, R0037's displacement `.L` read, and R0041's
  indexed `.L` read rows all remain unaffected — the project's first
  five-sibling check — see the parent Release Document, Section 2, and
  `../specs/move_aw_dn_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0044)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row and its own register-free address computation
  don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
