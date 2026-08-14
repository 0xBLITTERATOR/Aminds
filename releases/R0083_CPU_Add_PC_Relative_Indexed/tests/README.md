# R0083 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0083 joint ownership). 19 new tests
  (1934 total checks in file). New `add_l_pcix_opcode(dst)` helper.
  Dedicated coverage for: basic sum, address-register-as-index,
  sign-extension of a word-sized index, full isolation (confirming
  every A register is completely untouched — there is no base
  register at all), N/Z boundaries, one representative V/C overflow
  quadrant, X mirrors C, system byte unaffected, A7-as-index in both
  user and supervisor mode, TWO distinct failure-point tests, ADD's
  own first NINE-sibling misdecode regression (against R0059's/
  R0072's/R0081's own already-frozen rows plus Dn,Dn and ADDA), and
  determinism — see the parent Release Document, Section 2, and
  `../specs/add_pcix_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the
  TWENTY-FIFTH consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0082) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
