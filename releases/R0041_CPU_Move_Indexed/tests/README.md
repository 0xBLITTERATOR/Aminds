# R0041 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0040 each
  extended, joint ownership). 52 new checks (1034 total). New
  `move_l_ix_opcode()` and `ix_extension_word()` helpers (the latter
  builds the brief-format extension word from its own four logical
  sub-fields, mirroring how every prior addressing mode got its own
  opcode-builder helper). Dedicated coverage for: the index register's
  own W/L size bit (via a directed success/failure contrast pair, one
  for a data-register index and one for an address-register index),
  the 8-bit displacement's own sign-extension, and A7 aliasing at the
  index-register role for the first time (in addition to the
  already-established base-register role). A FOUR-sibling non-
  collision proof confirms R0025's plain-indirect, R0029's
  postincrement, R0033's predecrement, and R0037's displacement `.L`
  read rows all remain unaffected — the project's first four-sibling
  check — see the parent Release Document, Section 2, and
  `../specs/move_ix_dn_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0040)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row and its own extension-word sub-field decoding
  don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
