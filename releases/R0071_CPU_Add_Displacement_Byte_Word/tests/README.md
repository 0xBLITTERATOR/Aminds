# R0071 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0071 joint ownership). 84 new tests
  (1264 total checks in file). New `add_b_di_opcode`/`add_w_di_opcode`/
  `add_b_dn_di_opcode`/`add_w_dn_di_opcode(dst_or_src, an)` helpers.
  Dedicated coverage for: basic sum/write, negative (sign-extended)
  displacement, no auto-modify side effect (explicitly confirmed for
  A7 too — neither byte-size exception applies to Displacement), full
  isolation, a full four-quadrant V/C boundary matrix per size,
  failure-point tests, misdecode regression against every sibling row,
  determinism, and repeated-N-times accumulation — see the parent
  Release Document, Section 2, and
  `../specs/add_di_dn_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the THIRTEENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0070) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
