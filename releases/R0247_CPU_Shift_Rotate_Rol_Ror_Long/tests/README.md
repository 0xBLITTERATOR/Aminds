# R0247 — Test Assets

- `tests/machine/test_cpu_rol.c` (repository root) — **new file**. 18
  checks covering `ROL.L #<data>,Dn`: return/pc, the wrapped-bit proof
  (contrasted against ASL's own bit-loss), the "field 0 means 8"
  convention, the two-sided X-independence proof (unchanged whether C
  ends up set or clear), V-always-clear, register-field isolation,
  system-byte isolation, non-collision regressions against ROR's own
  and ASL's own real opcodes, and determinism.
- `tests/machine/test_cpu_ror.c` (repository root) — **new file**. 18
  checks covering `ROR.L #<data>,Dn`, substituting the bottom-to-top
  wrap proof (contrasted against ASR's own sign-extending bit-loss).
- Every other pre-R0247 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — two new executable targets, two new `add_test`
  entries, new `verify` target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_rol
build/test_cpu_ror
```
