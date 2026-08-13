# R0075 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0075 joint ownership). 22 new tests
  (1528 total checks in file). New `add_l_aw_opcode(dst)` helper —
  structurally different from every prior `add_*_opcode` helper in the
  file, since Absolute Short has no address-register field to encode
  at all (only the destination Dn register varies). Dedicated coverage
  for: basic sum, sign-extension of the extension word into a high
  32-bit address (directed failure test), zero-address, full
  isolation (including confirming every A register, not just D
  registers, is untouched — no register operand at all), a full
  four-quadrant V/C boundary matrix, TWO distinct failure-point tests
  (extension word vs effective address), misdecode regression against
  ALL FIVE of ADD's own already-frozen ea-mode siblings plus Dn,Dn and
  ADDA's own opmode-111 shape, determinism, and a repeated-N-times
  test confirming the `4*N` pc advancement — see the parent Release
  Document, Section 2, and `../specs/add_aw_dn_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the SEVENTEENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0074) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
