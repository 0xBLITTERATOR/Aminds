# R0058 — Test Assets

- `tests/machine/test_cpu_move.c` (repository root) — **extended in
  place** (same file R0008 created, and R0009/R0025-R0057 each
  extended, joint ownership; the LAST Release to extend it for a MOVE
  addressing-mode reason). 47 new tests (2219 total checks in file).
  New `move_b_imm_opcode(dst)`/`move_w_imm_opcode(dst)` helpers,
  mirroring `move_b_pcix_opcode`/`move_w_pcix_opcode`'s own shape from
  R0056. Dedicated coverage for: direct value fetch with no effective
  address at all, a DEDICATED test proving the byte form reads a full
  16-bit word and masks to the low byte (per Musashi's own
  `m68ki_read_imm_8`), full isolation across all seven A registers,
  and a SINGLE failure-point test per size. A NINE-sibling
  non-collision proof — the project's FINAL one for MOVE — confirms
  R0027's plain-indirect, R0031's postincrement, R0035's predecrement,
  R0039's displacement, R0043's indexed, R0047's Absolute Short,
  R0051's Absolute Long, R0054's PC-relative Displacement, and R0056's
  PC-relative Indexed rows all remain unaffected — see the parent
  Release Document, Section 2, and
  `../specs/move_imm_dn_semantics_bw.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c`,
  `test_cpu_bra.c`, `test_cpu_bcc.c`, `test_cpu_bsr_rts.c`,
  `test_cpu_scc.c`, `test_cpu_dbcc.c` (repository root, R0002-R0057)
  — deliberately **not** modified. All nineteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table rows don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
