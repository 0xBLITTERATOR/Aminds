# R0233 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 18 new checks covering ADDQ.B/W #<data>,(An)+: basic write
  at the pre-increment address, the A3-advances-by-1 proof at byte
  width, the A7-advances-by-2 proof (the genuinely new structural
  fact) in both privilege modes, word-width advancement, the
  re-confirmed V-and-C-never-both-set boundary sweep at byte width,
  system-byte isolation, destination read-failure behavior, a
  non-collision regression confirming the AI shape still decodes
  through its own handler and does NOT increment, and determinism
  (both `cpu` and memory checked). No existing tests needed updating
  this Release.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 18 new checks covering SUBQ.B/W #<data>,(An)+.
- Every other pre-R0233 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
