# R0250 — Test Assets

- `tests/machine/test_cpu_lsl.c` (repository root) — **extended in
  place**. 23 new checks covering `LSL.L Dx,Dy`: return/pc, `count ==
  0` leaves the destination completely unchanged with `X` proven
  untouched, the `count == 32` degenerate collapse with `V` proven
  STILL clear (contrast against ASL's own R0249 finding), the `count >
  32` unconditional `C`/`X`-clear behavior, count-register masking to
  6 bits, the same-register (`LSL.L D3,D3`) read-before-write proof,
  register-field isolation, system-byte isolation, a double
  non-collision regression, and determinism.
- `tests/machine/test_cpu_lsr.c` (repository root) — **extended in
  place**. 23 new checks covering `LSR.L Dx,Dy`, substituting the
  genuinely different `count > 32` behavior (`C`/`X` clear
  unconditionally, directly contrasted against ASR's own R0249
  finding where the sign governs every count `>= 32` alike).
- Every other pre-R0250 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (both files extended, not
  forked); only the `verify` target's own descriptive echo strings
  updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_lsl
build/test_cpu_lsr
```
