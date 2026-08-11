# R0037 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0036 each
  extended, joint ownership). 40 new checks (770 total). New
  `move_l_di_opcode()` helper. THE FIRST TWO-WORD MOVE ADDRESSING-MODE
  INSTRUCTION is given dedicated coverage of `pc` advancing by 4 (not
  2), SIGN-EXTENSION is proven by direct positive/negative contrast,
  and TWO INDEPENDENT FAILURE POINTS (extension-word read, then
  effective-address read) are each tested separately with full
  `memcmp` non-partial-update proofs. A THREE-sibling non-collision
  proof confirms R0025's plain-indirect, R0029's postincrement, and
  R0033's predecrement `.L` read rows all remain unaffected — see the
  parent Release Document, Section 2, and
  `../specs/move_di_dn_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0036)
  — deliberately **not** modified. All eighteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row and the new two-word/sign-extension machinery
  don't disturb any unrelated instruction (including BRA/Bcc/DBcc's
  own extension-word reads, which this Release's own handler reuses
  the same underlying primitive as but does not modify).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
