# R0251 — Test Assets

- `tests/machine/test_cpu_rol.c` (repository root) — **extended in
  place**. 25 new checks covering `ROL.L Dx,Dy`: return/pc, the
  `orig_shift == 0` vs. `orig_shift == 32` divergence proven with the
  identical destination value in both cases, a basic nonzero-count
  rotation, the count register masked to 6 bits and then reduced
  modulo 32 in one combined test, the two-sided X-never-touched proof,
  V always clear, the same-register (`ROL.L D3,D3`) read-before-write
  proof, register-field isolation, system-byte isolation, a double
  non-collision regression, and determinism.
- `tests/machine/test_cpu_ror.c` (repository root) — **extended in
  place**. 25 new checks covering `ROR.L Dx,Dy`, substituting bit 31
  (not bit 0, unlike ROL) as the single-bit C source at the
  full-multiple-of-32 special state.
- Every other pre-R0251 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (both files extended, not
  forked); only the `verify` target's own descriptive echo strings
  updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_rol
build/test_cpu_ror
```
