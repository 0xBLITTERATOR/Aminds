# R0022 — Test Assets

- `tests/machine/test_cpu_bsr_rts.c` (repository root) — **new file**,
  covering BSR, RTS, and the new `am_cpu_get_a7`/`am_cpu_set_a7`
  accessors together (two mnemonics sharing one new mechanism,
  mirroring R0016's and R0021's own bundling logic). 61 checks,
  including a full BSR-then-RTS round-trip test. See the parent
  Release Document, Section 2, and `../specs/bsr_rts_semantics.md`.
- `tests/machine/test_cpu_bra.c` and `tests/machine/test_cpu_bcc.c`
  (repository root) — **corrected in place**: both files' own
  `OPCODE_BSR_SHAPE` (`0x6100`) regression tests, proactively created
  in R0020 and R0021 respectively, now assert BSR's own real
  push-and-branch effect instead of `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
- `tests/machine/test_cpu_instruction_cycle.c` (repository root) —
  **corrected in place**, reaching back to R0004 (eighteen Releases):
  its own `TEST_OPCODE_RTS` example (used since that file's creation
  to prove atomic rejection of an unimplemented-but-legal opcode) is
  swapped to `TRAP #0` (`0x4E40`), since RTS is now real. The test's
  own name and purpose are unchanged - only the illustrative opcode
  moved. See `../specs/bsr_rts_semantics.md` for why this is a
  different sub-case from every prior "own regression opcode now
  real" correction.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_moveq.c`, `test_cpu_clr.c`, `test_cpu_not.c`,
  `test_cpu_swap.c`, `test_cpu_ext.c`, `test_cpu_move.c`,
  `test_cpu_add.c`, `test_cpu_sub.c`, `test_cpu_cmp.c`,
  `test_cpu_and.c`, `test_cpu_or.c`, `test_cpu_eor.c` (repository
  root, R0002-R0019) — deliberately **not** modified. All fourteen
  continuing to pass unmodified, with zero-line `git diff`s, is the
  regression proof that the new stack mechanism and the two new
  accessors don't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
