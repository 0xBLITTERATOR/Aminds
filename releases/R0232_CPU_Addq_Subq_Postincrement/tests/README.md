# R0232 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 24 new checks covering ADDQ.L #<data>,(An)+: basic write at
  the pre-increment address, the address-register-incremented-by-four
  proof, register-field extraction/isolation, V/C boundary re-
  confirmation, X mirroring C, system-byte isolation, A7's own usp/ssp
  aliasing (with the increment applied correctly), destination
  read-failure behavior (increment NOT applied), a non-collision
  regression confirming the Address Register Indirect shape still
  decodes through its own handler and does NOT increment, and
  determinism (both `cpu` and memory checked). No existing tests
  needed updating this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 24 new checks covering SUBQ.L #<data>,(An)+.
- Every other pre-R0232 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
