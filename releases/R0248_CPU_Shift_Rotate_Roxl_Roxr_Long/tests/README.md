# R0248 — Test Assets

- `tests/machine/test_cpu_roxl.c` (repository root) — **new file**. 24
  checks covering `ROXL.L #<data>,Dn`: return/pc, old `X` rotating
  into the vacated bit (proven with a same-operand, different-starting-
  `X` pair), `C` and new `X` set TOGETHER in both directions, the
  "field 0 means 8" convention, V-always-clear, register-field
  isolation, system-byte isolation, a triple non-collision regression
  against ROL's own, ROR's own, and ROXR's own real opcodes, and
  determinism.
- `tests/machine/test_cpu_roxr.c` (repository root) — **new file**. 24
  checks covering `ROXR.L #<data>,Dn`, mirroring ROXL's own battery in
  the opposite rotation direction.
- Every other pre-R0248 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — two new executable targets, two new `add_test`
  entries, new `verify` target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_roxl
build/test_cpu_roxr
```
