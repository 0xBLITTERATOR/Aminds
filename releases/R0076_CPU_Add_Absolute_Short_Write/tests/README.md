# R0076 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0076 joint ownership). 24 new tests
  (1572 total checks in file). New `add_l_dn_aw_opcode(src)` helper —
  structurally different from every prior `add_*_dn_opcode` helper in
  the file, since Absolute Short has no address-register field to
  encode at all (only the source Dn register varies). Dedicated
  coverage for: basic sum written back to the effective address,
  source register unchanged, sign-extension of the extension word into
  a high 32-bit address (directed failure test), zero-address, full
  isolation (including confirming every A register, not just D
  registers, is untouched — no register operand at all), a full
  four-quadrant V/C boundary matrix, THREE distinct failure-point
  tests (extension word, destination read, and the documented
  "read implies write" success confirmation), misdecode regression
  against R0075's own new read-direction row plus every other ADD
  write-direction sibling, determinism, and a repeated-N-times test
  confirming the `4*N` pc advancement — see the parent Release
  Document, Section 2, and `../specs/add_dn_aw_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the EIGHTEENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0075) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
