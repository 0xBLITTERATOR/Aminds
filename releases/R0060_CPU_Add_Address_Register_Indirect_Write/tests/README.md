# R0060 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059+R0060 joint ownership). 24 new tests
  (233 total checks in file). New `add_l_dn_ai_opcode(src, dst_an)`
  helper. Dedicated coverage for: the read-modify-write fact itself
  (Memory's own OLD value read and added, not overwritten), source
  register left unchanged, full isolation, a full four-quadrant V/C
  boundary matrix with operand roles swapped from R0059's own, A7-as-
  destination-address in both privilege modes, and misdecode
  regression against ADD.L (An),Dn, ADD.L Dn,Dn, ADDA.L, and —
  notably — MOVE.L Dn,(An)'s own real opcode, confirming it still
  performs a plain overwrite rather than a read-modify-write — see
  the parent Release Document, Section 2, and
  `../specs/add_dn_ai_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the second
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0059) —
  deliberately **not** modified. Continuing to pass unmodified, with
  zero-line `git diff`s, is the regression proof that the new table
  row doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
