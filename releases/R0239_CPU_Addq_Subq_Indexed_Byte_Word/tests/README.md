# R0239 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 31 new checks covering ADDQ.B/W #<data>,(d8,An,Xn):
  return/pc advance-by-4, effective-address write with stale-bit
  preservation, address-register-as-index proof at byte width,
  no-auto-modify proof for BOTH base and index registers, N/Z/V/C/X
  boundary re-confirmation, system-byte isolation, A7's own usp/ssp
  aliasing in both roles and both privilege modes, extension-word
  read-failure behavior, a non-collision regression confirming the
  `.L`-size Indexed shape still decodes through its own handler, and
  determinism (both `cpu` and memory checked). No existing tests
  needed updating this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 31 new checks covering SUBQ.B/W #<data>,(d8,An,Xn).
- Every other pre-R0239 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
