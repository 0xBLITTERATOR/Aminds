# R0018 — Test Assets

- `tests/machine/test_cpu_eor.c` (repository root) — **extended in
  place** (same file R0017 created, joint ownership). 77 new checks
  (118 total). The `eor_opcode(dn, ea)` helper is generalized to
  `eor_opcode(match, dn, ea)` plus `eor_l_opcode`/`eor_b_opcode`/
  `eor_w_opcode` wrappers, mirroring `test_cpu_add.c`'s and
  `test_cpu_sub.c`'s own R0013/R0014 generalization exactly. New
  `.B`/`.W` sections each lead with the same two role-reversal-focused
  tests EOR.L had (`..._writes_to_ea_register_not_dn_register`,
  `..._field_order_is_not_accidentally_symmetric`), adapted for narrow
  width - see the parent Release Document, Section 2, and
  `../specs/logical_eor_semantics_bw.md`.
- `tests/machine/test_cpu_cmp.c` (repository root) — **corrected in
  place**, the session's first cross-mnemonic occurrence of the "own
  regression opcode now real" pattern. `OPCODE_CMP_OPMODE_100_SHAPE`'s
  comment is corrected to name EOR.B Dn,Dn precisely (replacing the
  "CMPM's territory" framing R0016 introduced and R0017 already
  flagged as imprecise but deliberately left unfixed for this
  Release). `test_cmp_does_not_misdecode_opmode_100_shaped_opcode`'s
  body now asserts EOR.B's real self-XOR-to-zero effect instead of
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED` - same test name, same constant
  name, new assertion. Net +1 check (2 removed, 3 added), 119 total in
  this suite.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_and.c`, `test_cpu_or.c` (repository root, R0002-R0016) —
  deliberately **not** modified. All thirteen continuing to pass
  unmodified, with zero-line `git diff`s, is the regression proof that
  the two new EOR.B/W table rows don't disturb any unrelated
  instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
