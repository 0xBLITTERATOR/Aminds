# R0238 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 26 new checks covering ADDQ.L #<data>,(d8,An,Xn):
  return/pc advance-by-4, effective-address write with base-address
  poison proof, address-register-as-index proof, no-auto-modify proof
  for BOTH base and index registers, register-field extraction/
  isolation, V/C boundary re-confirmation, A7's own usp/ssp aliasing
  in both roles (base, index) and both privilege modes (four
  combinations), extension-word read-failure behavior, a
  non-collision regression confirming the Displacement shape still
  decodes through its own handler, and determinism (both `cpu` and
  memory checked). No existing tests needed updating this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 26 new checks covering SUBQ.L #<data>,(d8,An,Xn).
- Every other pre-R0238 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
