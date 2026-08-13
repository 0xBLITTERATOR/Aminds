# R0067 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0067 joint ownership). 23 new tests (797
  total checks in file). New `add_l_dn_pd_opcode(src, dst_an)` helper.
  Dedicated coverage for: the read-modify-write-plus-decrement fact
  (with a poison value confirming the original address is never
  written), source register unchanged, full isolation, a full
  four-quadrant V/C boundary matrix, A7-as-destination-address in both
  privilege modes, and misdecode regression against ADD.L -(An),Dn,
  ADD.L Dn,(An), ADD.L Dn,(An)+, and ADDA.L — see the parent Release
  Document, Section 2, and `../specs/add_dn_pd_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the NINTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0066) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
