# R0065 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0065 joint ownership). 92 new tests (693
  total checks in file). New `add_b_pi_opcode`/`add_w_pi_opcode`/
  `add_b_dn_pi_opcode`/`add_w_dn_pi_opcode(dst_or_src, an)` helpers.
  Dedicated coverage for: basic sum/write, the correct (A7-aware)
  postincrement amount, read-before-incrementing or read-modify-write
  ordering, full isolation, a full four-quadrant V/C boundary matrix
  per size, **the A7 byte-size postincrement exception re-confirmed
  for ADD** in both privilege modes and both directions, read failure,
  misdecode regression against every sibling row, determinism, and
  repeated-N-times accumulation — see the parent Release Document,
  Section 2, and `../specs/add_pi_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the SEVENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0064) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
