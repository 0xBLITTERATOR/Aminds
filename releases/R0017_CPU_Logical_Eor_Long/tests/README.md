# R0017 — Test Assets

- `tests/machine/test_cpu_eor.c` (repository root) — **new file**, new
  mnemonic. 39 checks. Uses an `eor_opcode(dn, ea)` helper -
  deliberately named to match the real `EOR Dn,<ea>` syntax order,
  not `(dst, src)` the way every other opcode helper in this project
  is named, since that naming would be actively misleading here (`Dn`
  is the source, `<ea>` is the destination). The first two test
  functions (`test_eor_writes_to_ea_register_not_dn_register`,
  `test_eor_field_order_is_not_accidentally_symmetric`) exist
  specifically to catch a copy-pasted AND/OR-style role assignment -
  see the parent Release Document, Section 2, and
  `../specs/logical_eor_semantics.md`.
- `tests/machine/test_machine_skeleton.c`, `test_cpu_reset.c`,
  `test_cpu_instruction_cycle.c`, `test_cpu_moveq.c`, `test_cpu_clr.c`,
  `test_cpu_not.c`, `test_cpu_swap.c`, `test_cpu_ext.c`,
  `test_cpu_move.c`, `test_cpu_add.c`, `test_cpu_sub.c`,
  `test_cpu_cmp.c`, `test_cpu_and.c`, `test_cpu_or.c` (repository
  root, R0002-R0016) — deliberately **not** modified, including
  `test_cpu_cmp.c`: confirmed (not merely assumed) that this
  Release's opcode does not overlap its `0xB100` regression - that
  correction is deferred to whichever future Release implements
  EOR.B. All fourteen continuing to pass unmodified, with zero-line
  `git diff`s, is the regression proof that EOR.L's new dispatch
  table row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
