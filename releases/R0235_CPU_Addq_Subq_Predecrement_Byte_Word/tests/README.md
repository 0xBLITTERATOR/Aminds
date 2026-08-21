# R0235 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **extended in
  place**. 18 new checks covering ADDQ.B/W #<data>,-(An): basic write
  at the new (decremented) address, the A3-decrements-by-1 proof at
  byte width, the A7-decrements-by-2 proof (the genuinely new
  structural fact) in both privilege modes, word-width decrement, the
  re-confirmed V-and-C-never-both-set boundary sweep at byte width,
  system-byte isolation, destination read-failure behavior, a
  non-collision regression confirming the Postincrement shape still
  decodes through its own handler and INCREMENTS (proving which
  handler ran), and determinism (both `cpu` and memory checked). Every
  test address deliberately pre-planned into separated opcode/data
  ranges, applying R0234's own address-collision lesson proactively -
  zero test-authoring bugs this Release. No existing tests needed
  updating.
- `tests/machine/test_cpu_subq.c` (repository root) — the symmetric
  extension, 18 new checks covering SUBQ.B/W #<data>,-(An).
- Every other pre-R0235 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
build/test_cpu_subq
```
