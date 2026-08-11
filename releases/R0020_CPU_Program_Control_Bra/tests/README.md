# R0020 — Test Assets

- `tests/machine/test_cpu_bra.c` (repository root) — **new file**, new
  mnemonic, new instruction family (the milestone's first Program
  Control instruction). 28 checks across 17 test functions. Uses a
  `bra_opcode(disp_byte)` helper (only one operand field exists - no
  `dst`/`src` pair the way every two-operand handler's own test file
  needed). Boundary coverage (byte min/max, word min/max) plays the
  same role ADD/SUB/CMP's own V/C boundary matrices played, adapted to
  BRA's own "displacement range" story instead of a CCR-value story
  (BRA sets no flags at all). See the parent Release Document, Section
  2, and `../specs/bra_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_cmp.c`, `test_cpu_and.c`, `test_cpu_or.c`,
  `test_cpu_eor.c` (repository root, R0002-R0019) — deliberately
  **not** modified. BRA's own opcode space (`0x6000`-`0x60FF`, top
  nibble `0110`) has never been touched by any prior release's own
  regression-opcode constants - all fifteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the new table row and the first handler-initiated Memory read don't
  disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
