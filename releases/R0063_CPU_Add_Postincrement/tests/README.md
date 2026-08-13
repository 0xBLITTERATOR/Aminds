# R0063 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0063 joint ownership). 22 new tests
  (453 total checks in file). New `add_l_pi_opcode(dst, src_an)`
  helper. Dedicated coverage for: read-before-increment ordering (a
  test plants different values at the pre- and post-increment
  addresses), address register incrementing by exactly 4, full
  isolation, a full four-quadrant V/C boundary matrix, A7-as-base in
  both privilege modes (confirming usp/ssp themselves increment), and
  misdecode regression against ADD.L (An),Dn, ADD.L Dn,Dn, and
  ADDA.L — see the parent Release Document, Section 2, and
  `../specs/add_pi_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the fifth
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0062) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
