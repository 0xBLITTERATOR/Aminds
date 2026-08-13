# R0077 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0077 joint ownership). 48 new tests
  (1658 total checks in file). New `add_b_aw_opcode(dst)`/
  `add_w_aw_opcode(dst)`/`add_b_dn_aw_opcode(src)`/
  `add_w_dn_aw_opcode(src)` helpers. Dedicated coverage per handler:
  basic sum / write-back preserving the destination's own upper bits,
  full isolation (confirming every A register, including A7, is
  untouched — no register operand at all, at either size), N/Z/V/C/X
  boundaries (one representative overflow quadrant per size, per the
  project's own established byte/word-wave economy — full four-quadrant
  coverage stays at the `.L`-establishing release), system byte
  unaffected, TWO distinct failure-point tests (extension word,
  effective-address read/write), misdecode regression against R0061's/
  R0062's own byte/word plain-indirect rows, R0075's/R0076's own `.L`
  absolute-short rows, and each other's own new sibling rows within
  this Release, and determinism — see the parent Release Document,
  Section 2 and Section 9's own "Errors and fixes" note, and
  `../specs/add_aw_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the NINETEENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0076) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
