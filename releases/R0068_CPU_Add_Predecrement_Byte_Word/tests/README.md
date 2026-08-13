# R0068 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0068 joint ownership). 92 new tests (991
  total checks in file). New `add_b_pd_opcode`/`add_w_pd_opcode`/
  `add_b_dn_pd_opcode`/`add_w_dn_pd_opcode(dst_or_src, an)` helpers.
  Dedicated coverage for: basic sum/write, the correct (A7-aware)
  predecrement amount, decrement-before-access or read-modify-write
  ordering (with poison values proving the original address is never
  touched), full isolation, a full four-quadrant V/C boundary matrix
  per size, **the A7 byte-size predecrement exception re-confirmed for
  ADD** in both privilege modes and both directions, read failure,
  misdecode regression against every sibling row, determinism, and
  repeated-N-times accumulation — see the parent Release Document,
  Section 2, and `../specs/add_pd_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the TENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0067) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
