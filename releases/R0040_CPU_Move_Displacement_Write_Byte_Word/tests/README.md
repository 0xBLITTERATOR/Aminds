# R0040 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0039 each
  extended, joint ownership). 88 new checks (982 total). New
  `move_b_dn_di_opcode()`/`move_w_dn_di_opcode()` helpers. Reapplies
  R0038's own sign-extension and two-word `pc` advancement on the
  write side at narrow widths, and its own two-step-fallible-operation
  discipline (extension-word read, effective-address write) at each
  size. Dual three-sibling non-collision proofs (one per size) confirm
  R0028's plain-indirect, R0032's postincrement, and R0036's
  predecrement byte/word write rows all remain unaffected — see the
  parent Release Document, Section 2, and
  `../specs/move_dn_di_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0039)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the two new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
