# R0069 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0069 joint ownership). 27 new tests
  (1047 total checks in file). New `add_l_di_opcode(dst, src_an)`
  helper. Dedicated coverage for: positive/negative (sign-extended)
  displacement, zero-displacement equivalence to plain indirect, no
  auto-modify side effect, full isolation, a full four-quadrant V/C
  boundary matrix, A7-as-base in both privilege modes, TWO distinct
  failure-point tests (extension word vs effective address), misdecode
  regression against every sibling row, determinism, and a
  repeated-N-times test confirming the `4*N` pc advancement — see the
  parent Release Document, Section 2, and
  `../specs/add_di_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the ELEVENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0068) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
