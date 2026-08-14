# R0084 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0084 joint ownership). 25 new tests
  (1980 total checks in file). New `add_b_pcix_opcode(dst)`/
  `add_w_pcix_opcode(dst)` helpers. Dedicated coverage per handler:
  basic sum, destination upper-bits preservation, full isolation
  (confirming every A register is untouched — there is no base
  register at all), N/Z boundaries, one representative V/C overflow
  quadrant per size, X mirrors C, system byte unaffected, TWO distinct
  failure-point tests per handler, misdecode regression against
  R0061's own byte/word plain-indirect row, R0083's own `.L`
  PC-relative-indexed row, and each other's own new sibling row within
  this Release, and determinism — see the parent Release Document,
  Section 2, and `../specs/add_pcix_dn_semantics_bw.md`. Every new
  test's own target address was deliberately placed well clear of the
  opcode/extension-word region, proactively applying R0083's own
  just-caught lesson.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the
  TWENTY-SIXTH consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0083) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
