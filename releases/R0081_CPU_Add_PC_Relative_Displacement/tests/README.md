# R0081 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0081 joint ownership). 20 new tests
  (1857 total checks in file). New `add_l_pcdi_opcode(dst)` helper.
  Dedicated coverage for: a self-overlap test proving the base is
  EXACTLY `pc+2` (not the opcode's own address, not the address after
  the extension word), basic sum, negative (sign-extended)
  displacement, full isolation (confirming every A register, including
  A7, is untouched — no register operand at all, the base is the
  program counter itself), a full four-quadrant V/C boundary matrix,
  TWO distinct failure-point tests (extension word, effective
  address), an eight-sibling misdecode regression (against R0059's/
  R0069's/R0075's/R0078's own already-frozen rows, plus Dn,Dn and
  ADDA's own opmode-111 shape), and determinism — see the parent
  Release Document, Section 2, and
  `../specs/add_pcdi_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the TWENTY-THIRD
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0080) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
