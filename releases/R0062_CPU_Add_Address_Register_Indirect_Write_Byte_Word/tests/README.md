# R0062 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059+R0060+R0061+R0062 joint ownership). 40
  new tests (404 total checks in file). New
  `add_b_dn_ai_opcode(src, dst_an)`/`add_w_dn_ai_opcode(src, dst_an)`
  helpers. Dedicated coverage for: the read-modify-write fact at
  narrower widths, source register left unchanged, full isolation, a
  full four-quadrant V/C boundary matrix per size with operand roles
  swapped, A7-as-destination-address in both privilege modes, and
  misdecode regression against ADD.B/W (An),Dn, ADD.L Dn,(An), and
  ADDA.W — see the parent Release Document, Section 2, and
  `../specs/add_dn_ai_semantics_bw.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the fourth
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0061) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
