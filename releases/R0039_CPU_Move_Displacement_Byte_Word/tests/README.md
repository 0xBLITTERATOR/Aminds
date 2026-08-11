# R0039 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0038 each
  extended, joint ownership). 80 new checks (894 total). New
  `move_b_di_opcode()`/`move_w_di_opcode()` helpers. Reapplies R0037's
  own sign-extension and two-word `pc` advancement at narrow widths,
  and its own two-step-fallible-read discipline at each size. Dual
  three-sibling non-collision proofs (one per size) confirm R0027's
  plain-indirect, R0031's postincrement, and R0035's predecrement
  byte/word read rows all remain unaffected — see the parent Release
  Document, Section 2, and `../specs/move_di_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0038)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the two new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
