# R0014 — Test Assets

- `tests/machine/test_cpu_sub.c` (repository root) — **extended, not
  forked**. Owned jointly by R0011 (SUB.L Dn,Dn, 47 checks) and R0014
  (SUB.B/W Dn,Dn, 85 new checks, 132 total) — one file per mnemonic,
  matching the precedent `test_cpu_add.c` set for ADD.L/B/W
  (R0010/R0013). R0011's own 20 test functions remain textually
  present; two of them (`test_sub_does_not_misdecode_sub_b_shaped_opcode`,
  `_w_shaped_opcode`) are **updated in place** since this Release's
  own new opcodes invalidate their "not yet implemented" premise - the
  same update pattern R0013 established for ADD.B/W. See the parent
  Release Document, Section 2.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_cmp.c` (repository
  root, R0002-R0013) — deliberately **not** modified. All eleven
  continuing to pass unmodified, with zero-line `git diff`s, is the
  regression proof that SUB.B/W's new dispatch table rows don't
  disturb any unrelated instruction (including CMP's own still-
  unimplemented `0xB000`/`0xB040` regression opcodes, which correctly
  remain `AM_ERROR_OPCODE_NOT_IMPLEMENTED`).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
