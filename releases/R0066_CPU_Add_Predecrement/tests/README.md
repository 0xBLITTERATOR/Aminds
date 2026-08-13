# R0066 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0066 joint ownership). 22 new tests (742
  total checks in file). New `add_l_pd_opcode(dst, src_an)` helper.
  Dedicated coverage for: the decrement-before-access ordering (using
  distinct poison values at the original and new addresses), full
  isolation, a full four-quadrant V/C boundary matrix, A7-as-source-
  address in both privilege modes, read failure (address register
  untouched), misdecode regression against every sibling row, and a
  repeated-N-times test confirming both `pc` and the address register
  advance correctly — see the parent Release Document, Section 2, and
  `../specs/add_pd_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the EIGHTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0065) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
