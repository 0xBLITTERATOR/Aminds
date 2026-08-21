# R0231 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 24 new checks covering ADDQ.B/W #<data>,(An): basic write
  with stale-surrounding-bits preservation, address-register-
  unchanged, N/Z/V/C/X boundaries, the re-confirmed
  V-and-C-never-both-set boundary sweep at byte width, system-byte
  isolation, A7's own usp/ssp aliasing in both privilege modes,
  destination read-failure behavior, a non-collision regression
  confirming R0230's own `.L` `<ea>` shape still decodes through its
  own handler, and determinism (both `cpu` and memory checked). No
  existing tests needed updating this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 25 new checks covering SUBQ.B/W #<data>,(An).
- Every other pre-R0231 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
