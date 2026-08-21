# R0230 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 34 new checks covering ADDQ.L #<data>,(An): basic write,
  address-register-unchanged, register-field extraction/isolation,
  N/Z/V/C/X boundaries, the re-confirmed V-and-C-never-both-set
  boundary sweep, system-byte isolation, A7's own usp/ssp aliasing in
  both privilege modes, destination read/write failure behavior, two
  non-collision regressions (Dn-direct and An-direct shapes still
  decode through their own handlers), and determinism (both `cpu` and
  memory checked). ONE test updated in place:
  `test_addq_does_not_misdecode_addq_l_ai_shaped_opcode` — its opcode
  (`0x5290`) is now a real ADDQ.L-to-(An) encoding.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 34 new checks covering SUBQ.L #<data>,(An). ONE test
  updated in place: `test_subq_does_not_misdecode_subq_l_ai_shaped_opcode`.
- Every other pre-R0230 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
