# R0254 — Test Assets

- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/`test_cpu_bclr.c`/
  `test_cpu_bset.c` (repository root) — each **extended in place**
  with 29 new checks across 12 new tests, 2 per submode: Post-
  Increment (basic + failure), Pre-Decrement (basic + failure),
  Displacement (basic + failure), Indexed (basic + failure), Absolute
  Short (basic + failure), Absolute Long (basic + failure). See
  `specs/validation_strategy.md` for the exact per-submode coverage
  and why this Release's own battery is intentionally lighter per
  submode than R0253's own first-Memory-submode battery.
- Every other pre-R0254 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (all four files extended, not
  forked); only the `verify` target's own descriptive echo strings
  updated, worded from the outset to avoid special shell characters.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_btst
build/test_cpu_bchg
build/test_cpu_bclr
build/test_cpu_bset
```
