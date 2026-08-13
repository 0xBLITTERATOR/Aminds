# R0074 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0074 joint ownership). 60 new tests
  (1485 total checks in file). New `add_b_ix_opcode`/`add_w_ix_opcode`/
  `add_b_dn_ix_opcode`/`add_w_dn_ix_opcode(dst_or_src, an)` helpers
  (reuse R0072's own `ix_extension_word` helper). Dedicated coverage
  for: basic sum/write, no auto-modify side effect for both base and
  index registers, full isolation, a V/C boundary matrix, A7-as-base
  and A7-as-index across both privilege modes, failure-point tests,
  misdecode regression against every sibling row, and determinism —
  see the parent Release Document, Section 2, and
  `../specs/add_ix_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the SIXTEENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0073) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
