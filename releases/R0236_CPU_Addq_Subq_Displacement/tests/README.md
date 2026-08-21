# R0236 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 22 new checks covering ADDQ.L #<data>,(d16,An): return/pc
  advance-by-4, effective-address write with base-address poison
  proof, negative-displacement sign-extension, no-auto-modify proof,
  register-field extraction/isolation, V/C boundary re-confirmation,
  A7's own usp/ssp aliasing (base-register role only), extension-word
  read-failure behavior, a non-collision regression confirming the
  Predecrement shape still decodes through its own handler and
  DECREMENTS (proving which handler ran), and determinism (both `cpu`
  and memory checked). No existing tests needed updating this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 22 new checks covering SUBQ.L #<data>,(d16,An).
- Every other pre-R0236 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
