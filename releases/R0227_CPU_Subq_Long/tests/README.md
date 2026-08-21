# R0227 — Test Assets

- `tests/machine/test_cpu_subq.c` (repository root) — **new file**, new
  mnemonic. 43 checks covering basic arithmetic, the quick-data field's
  "0 means 8" rule, register-field extraction/isolation, N/Z
  boundaries, the reachable V/C boundary facts, the "V and C never
  both set" boundary sweep (symmetric to ADDQ.L's own R0225 sweep), X
  mirroring C, system-byte isolation, four misdecode regressions
  (SUBQ-to-An, SUBQ.B, SUBQ.W, a SUBQ.L `<ea>`-shaped opcode), a
  non-collision regression confirming ADDQ.L's own real opcode still
  works alongside SUBQ's new row, and determinism/repeatability.
- `tests/machine/test_cpu_addq.c` — ONE test updated in place:
  `test_addq_does_not_misdecode_subq_l_shaped_opcode`'s own opcode
  (`0x5380`) is now a real SUBQ.L encoding; the test keeps its name and
  purpose but now asserts SUBQ.L's own real effect.
- Every other pre-R0227 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — new `test_cpu_subq` executable target, `add_test`
  registration, and `verify` custom-target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_subq
```
