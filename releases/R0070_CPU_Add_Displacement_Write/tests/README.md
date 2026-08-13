# R0070 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0070 joint ownership). 24 new tests
  (1101 total checks in file). New `add_l_dn_di_opcode(src, dst_an)`
  helper. Dedicated coverage for: the read-modify-write-plus-
  extension-word fact, source register unchanged, sign-extended
  negative displacement, no auto-modify side effect, full isolation, a
  full four-quadrant V/C boundary matrix, A7-as-base in both privilege
  modes, THREE failure-point tests (extension word, destination read,
  and the documented "read implies write" success confirmation), and
  misdecode regression against ADD.L (d16,An),Dn, ADD.L Dn,(An), and
  ADDA.L — see the parent Release Document, Section 2, and
  `../specs/add_dn_di_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the TWELFTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0069) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
