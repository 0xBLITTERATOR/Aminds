# R0249 — Test Assets

- `tests/machine/test_cpu_asl.c` (repository root) — **extended in
  place**. 30 new checks covering `ASL.L Dx,Dy`: return/pc, `count ==
  0` leaves the destination completely unchanged with `X` proven
  untouched via a poisoned-beforehand check, the `count == 32`
  degenerate collapse (`C`/`X` from bit 0, `V` from "nonzero"), the
  `count > 32` unconditional `C`/`X`-clear behavior, count-register
  masking to 6 bits, the same-register (`ASL.L D3,D3`) read-before-
  write proof, register-field isolation, system-byte isolation, a
  double non-collision regression (quick-form and ASR's own
  register-count opcode), and determinism.
- `tests/machine/test_cpu_asr.c` (repository root) — **extended in
  place**. 30 new checks covering `ASR.L Dx,Dy`, substituting ASR's
  own sign-only `count >= 32` behavior (identical at `count == 32` and
  at a larger count, proving the genuine divergence from ASL's own
  count-sensitive shape).
- Every other pre-R0249 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (both files extended, not
  forked); only the `verify` target's own descriptive echo strings
  updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_asl
build/test_cpu_asr
```
