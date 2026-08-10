# R0013 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended, not
  forked**. Owned jointly by R0010 (ADD.L Dn,Dn, 50 checks) and R0013
  (ADD.B/W Dn,Dn, 89 new checks, 139 total) — one file per mnemonic,
  matching the precedent `test_cpu_move.c` set for MOVE.L/B/W
  (R0008/R0009). R0010's own 20 test functions remain textually
  present; two of them (`test_add_does_not_misdecode_add_b_shaped_opcode`,
  `_w_shaped_opcode`) are **updated in place** since this Release's
  own new opcodes invalidate their "not yet implemented" premise - the
  same update pattern `test_cpu_swap.c` used for EXT's opcodes in
  R0007. See the parent Release Document, Section 2.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_sub.c`, `test_cpu_cmp.c` (repository
  root, R0002-R0012) — deliberately **not** modified. All eleven
  continuing to pass unmodified, with zero-line `git diff`s, is the
  regression proof that ADD.B/W's new dispatch table rows don't
  disturb any unrelated instruction (including SUB's own still-
  unimplemented `0x9000`/`0x9040` regression opcodes, which correctly
  remain `AM_ERROR_OPCODE_NOT_IMPLEMENTED`).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
