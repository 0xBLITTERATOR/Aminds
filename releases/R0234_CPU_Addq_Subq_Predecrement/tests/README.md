# R0234 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 25 new checks covering ADDQ.L #<data>,-(An): the
  decrement-before-access proof (with an explicit poison value proving
  the original address stays untouched), register-field extraction/
  isolation, V/C boundary re-confirmation, X mirroring C, system-byte
  isolation, A7's own usp/ssp aliasing (with the decrement applied
  correctly), destination read-failure behavior (decrement NOT
  applied), a non-collision regression confirming the Postincrement
  shape still decodes through its own handler and INCREMENTS (proving
  which handler ran), and determinism (both `cpu` and memory checked).
  No existing tests needed updating this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 25 new checks covering SUBQ.L #<data>,-(An).
- Every other pre-R0234 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
