# R0072 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0072 joint ownership). 26 new tests
  (1316 total checks in file). New `add_l_ix_opcode(dst, src_an)` and
  `ix_extension_word(index_is_an, index_reg, index_is_long, disp8)`
  helpers. Dedicated coverage for: the three-term effective-address
  sum, data/address register as index (word- and long-sized), negative
  displacement, no auto-modify side effect, full isolation, a full
  four-quadrant V/C boundary matrix, A7-as-base AND A7-as-index in
  both privilege modes, two failure-point tests, misdecode regression
  against every sibling row, determinism, and a repeated-N-times test
  — see the parent Release Document, Section 2, and
  `../specs/add_ix_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the FOURTEENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0071) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
