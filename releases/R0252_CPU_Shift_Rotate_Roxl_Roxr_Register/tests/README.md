# R0252 — Test Assets

- `tests/machine/test_cpu_roxl.c` (repository root) — **extended in
  place**. 22 new checks covering `ROXL.L Dx,Dy`: return/pc, the
  `orig_shift == 0` vs. `orig_shift == 33` equivalence proven in both
  starting-X states, the `effective_shift == 32` boundary, old X
  rotating into a general bit position, count-register masking to 6
  bits and then modulo 33, the same-register (`ROXL.L D3,D3`)
  read-before-write proof, register-field isolation, V always clear,
  system-byte isolation, a triple non-collision regression, and
  determinism.
- `tests/machine/test_cpu_roxr.c` (repository root) — **extended in
  place**. 23 new checks covering `ROXR.L Dx,Dy`, mirroring ROXL's own
  battery in the opposite rotation direction.
- Every other pre-R0252 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (both files extended, not
  forked); only the `verify` target's own descriptive echo strings
  updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_roxl
build/test_cpu_roxr
```
