# R0073 — Test Assets

- `tests/machine/test_cpu_add.c` (repository root) — **extended in
  place** (R0010+R0013+R0059-R0073 joint ownership). 23 new tests
  (1366 total checks in file). New `add_l_dn_ix_opcode(src, dst_an)`
  helper (reuses R0072's own `ix_extension_word` helper). Dedicated
  coverage for: the read-modify-write-plus-brief-extension-word fact
  (with a poison value confirming the base-alone address is never
  written), source register unchanged, address register as index, no
  auto-modify side effect, full isolation, a full four-quadrant V/C
  boundary matrix, A7-as-base AND A7-as-index in both privilege modes,
  and misdecode regression against ADD.L (d8,An,Xn),Dn, ADD.L Dn,(An),
  and ADDA.L — see the parent Release Document, Section 2, and
  `../specs/add_dn_ix_semantics.md`.
- `tests/machine/test_cpu_move.c` — **NOT modified**, the FIFTEENTH
  consecutive Release to leave it untouched.
- All other prior test files (repository root, R0002-R0072) —
  deliberately **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
