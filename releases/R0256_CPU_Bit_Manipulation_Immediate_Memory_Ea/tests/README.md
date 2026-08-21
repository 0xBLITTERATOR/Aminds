# R0256 — Test Assets

- `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/`test_cpu_bclr.c`/
  `test_cpu_bset.c` (repository root) — each **extended in place**
  with 30 new checks across 12 new tests, 2 per submode: Post-
  Increment (basic + bit-number extension-word failure), Pre-
  Decrement (basic + failure), Displacement (ordering-proof basic +
  failure), Indexed (ordering-proof basic + failure), Absolute Short
  (ordering-proof basic + failure), Absolute Long (ordering-proof
  basic + failure). The DI/IX/AW/AL "basic" tests deliberately use
  numerically mismatched bit-number and addressing values to positively
  prove the two-extension-word ordering - see
  `specs/validation_strategy.md` for the full design rationale.
- Every other pre-R0256 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (all four files extended, not
  forked); only the `verify` target's own `COMMENT` acceptance-range
  wording updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_btst
build/test_cpu_bchg
build/test_cpu_bclr
build/test_cpu_bset
```
