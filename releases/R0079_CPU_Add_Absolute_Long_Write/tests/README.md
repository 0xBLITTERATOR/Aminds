# R0079 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0079 joint ownership). 21 new tests
  (1735 total checks in file). New `add_l_dn_al_opcode(src)` helper.
  Dedicated coverage for: basic sum written back to the effective
  address, source register unchanged, NO sign-extension (a directed
  test using a 32-bit value with its own top bit set), zero-address,
  full isolation (including confirming every A register, not just D
  registers, is untouched), a full four-quadrant V/C boundary matrix,
  THREE distinct failure-point tests (address word, destination read,
  and the write-success path), misdecode regression against R0078's
  own new read-direction row, R0076's own `.W`-sibling write-direction
  row, R0060's own plain-indirect write row, `ADD.L Dn,Dn` (R0010),
  and ADDA.L's own opmode-111 shape, determinism, and a
  repeated-N-times test confirming the `6*N` pc advancement — see the
  parent Release Document, Section 2, and
  `../specs/add_dn_al_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the TWENTY-FIRST
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0078) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
