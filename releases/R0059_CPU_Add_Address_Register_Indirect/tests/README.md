# R0059 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (same file R0010 created and R0013 extended, joint
  ownership). 20 new tests (183 total checks in file). New
  `add_l_ai_opcode(dst, src_an)` helper, mirroring
  `move_l_ai_opcode`'s own shape from R0025. Dedicated coverage for:
  basic Memory-sourced sum, address register left unchanged, full
  isolation, a full four-quadrant V/C boundary matrix (reused from
  R0010's own operand values), X-mirrors-C, A7-as-base in both
  privilege modes, and misdecode regression against both ADD.L Dn,Dn
  and ADDA.L's own opmode-111 shape — see the parent Release Document,
  Section 2, and `../specs/add_ai_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the first time
  since R0008 that a Release doesn't extend it. Confirms
  `read_address_register`/`am_memory_read32` are genuinely reusable
  outside MOVE without any change to MOVE's own file.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_sub.c`, `test_cpu_cmp.c`, `test_cpu_and.c`,
  `test_cpu_or.c`, `test_cpu_eor.c`, `test_cpu_bra.c`, `test_cpu_bcc.c`,
  `test_cpu_bsr_rts.c`, `test_cpu_scc.c`, `test_cpu_dbcc.c`
  (repository root, R0002-R0058) — deliberately **not** modified. All
  eighteen continuing to pass unmodified, with zero-line `git diff`s,
  is the regression proof that the new table row doesn't disturb any
  unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
