# R0043 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0042 each
  extended, joint ownership). 104 new checks (1193 total). New
  `move_b_ix_opcode()`/`move_w_ix_opcode()` helpers (reuse R0041's own
  `ix_extension_word()` builder unchanged). Reapplies R0041's own
  index-size directed-contrast tests, 8-bit-displacement sign-
  extension, and A7-at-both-roles coverage at narrow widths. Dual
  four-sibling non-collision proofs (one per size) confirm R0027's
  plain-indirect, R0031's postincrement, R0035's predecrement, and
  R0039's displacement byte/word read rows all remain unaffected — see
  the parent Release Document, Section 2, and
  `../specs/move_ix_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0042)
  — deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
