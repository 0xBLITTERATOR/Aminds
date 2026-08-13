# R0082 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0082 joint ownership). 25 new tests
  (1901 total checks in file). New `add_b_pcdi_opcode(dst)`/
  `add_w_pcdi_opcode(dst)` helpers. Dedicated coverage per handler:
  basic sum, destination upper-bits preservation, full isolation
  (confirming every A register is untouched — the base is the program
  counter itself), N/Z boundaries, one representative V/C overflow
  quadrant per size, X mirrors C, system byte unaffected, TWO distinct
  failure-point tests per handler, misdecode regression against
  R0061's own byte/word plain-indirect row, R0081's own `.L`
  PC-relative row, and each other's own new sibling row within this
  Release, and determinism — see the parent Release Document, Section
  2, and `../specs/add_pcdi_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the
  TWENTY-FOURTH consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0081) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
