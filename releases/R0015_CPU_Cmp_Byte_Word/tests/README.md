# R0015 — Test Assets

- `tests/machine/test_cpu_cmp.c` (repository root) — **extended, not
  forked**. Owned jointly by R0012 (CMP.L Dn,Dn, 41 checks) and R0015
  (CMP.B/W Dn,Dn, 75 new checks, 116 total) — one file per mnemonic,
  matching the precedent `test_cpu_add.c` and `test_cpu_sub.c` set for
  their own mnemonics. R0012's own 20 test functions remain textually
  present; two of them (`test_cmp_does_not_misdecode_cmp_b_shaped_opcode`,
  `_w_shaped_opcode`) are **updated in place** since this Release's
  own new opcodes invalidate their "not yet implemented" premise -
  the third occurrence of the pattern R0013 established. See the
  parent Release Document, Section 2.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c` (repository
  root, R0002-R0014) — deliberately **not** modified. All eleven
  continuing to pass unmodified, with zero-line `git diff`s, is the
  regression proof that CMP.B/W's new dispatch table rows don't
  disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
