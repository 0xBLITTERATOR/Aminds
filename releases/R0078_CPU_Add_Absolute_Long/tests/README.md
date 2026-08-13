# R0078 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0078 joint ownership). 19 new tests
  (1695 total checks in file). New `add_l_al_opcode(dst)` helper —
  structurally identical in shape to `add_l_aw_opcode` (only the
  destination Dn register varies), but paired with a 32-bit
  `am_memory_write32` for its own address extension rather than a
  16-bit `am_memory_write16`. Dedicated coverage for: basic sum, NO
  sign-extension (a directed test using a 32-bit value with its own
  top bit set, distinguishing this from Absolute Short's own
  sign-extension finding), zero-address, full isolation, a full
  four-quadrant V/C boundary matrix, TWO distinct failure-point tests
  (address word, effective address), misdecode regression against
  R0075's own `.W` sibling and every other prior ADD row, determinism,
  and a repeated-N-times test confirming the `6*N` pc advancement —
  see the parent Release Document, Section 2, and
  `../specs/add_al_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the TWENTIETH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0077) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
