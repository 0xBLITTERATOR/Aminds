# R0061 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059+R0060+R0061 joint ownership). 40 new
  tests (317 total checks in file). New `add_b_ai_opcode(dst,
  src_an)`/`add_w_ai_opcode(dst, src_an)` helpers. Dedicated coverage
  for: basic sum, destination upper bits preserved, address register
  unchanged, full isolation, a full four-quadrant V/C boundary matrix
  per size, A7-as-base in both privilege modes, and misdecode
  regression against ADD.L (An),Dn, ADD.B/W Dn,Dn, and ADDA.W's own
  opmode-011 shape — see the parent Release Document, Section 2, and
  `../specs/add_ai_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the third
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0060) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
