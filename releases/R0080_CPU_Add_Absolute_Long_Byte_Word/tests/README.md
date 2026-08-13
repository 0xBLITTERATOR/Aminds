# R0080 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0080 joint ownership). 49 new tests
  (1821 total checks in file). New `add_b_al_opcode(dst)`/
  `add_w_al_opcode(dst)`/`add_b_dn_al_opcode(src)`/
  `add_w_dn_al_opcode(src)` helpers. Dedicated coverage per handler:
  basic sum / write-back preserving the destination's own upper bits,
  full isolation (confirming every A register, including A7, is
  untouched), N/Z/V/C/X boundaries (one representative overflow
  quadrant per size, per the project's own established byte/word-wave
  economy), system byte unaffected, TWO/THREE distinct failure-point
  tests (address word, effective-address read/write), misdecode
  regression against R0061's/R0062's own byte/word plain-indirect
  rows, R0075's own `.W` sibling, R0078's/R0079's own `.L`
  absolute-long rows, and each other's own new sibling rows within
  this Release, and determinism — see the parent Release Document,
  Section 2, and `../specs/add_al_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the TWENTY-SECOND
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0079) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
