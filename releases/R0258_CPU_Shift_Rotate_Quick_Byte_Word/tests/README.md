# R0258 — Test Assets

- `tests/machine/test_cpu_asl.c` (repository root) — **extended in
  place** with 23 new checks across 15 new tests (the extra two tests
  relative to its own siblings cover the ASL.B-specific
  width==data==8 V-flag boundary: one confirming the clearing case,
  one confirming the value distinguishing the correct formula from
  the naive generalization).
- `tests/machine/test_cpu_asr.c`, `test_cpu_lsl.c`, `test_cpu_lsr.c`,
  `test_cpu_rol.c`, `test_cpu_ror.c`, `test_cpu_roxl.c`,
  `test_cpu_roxr.c` (repository root) — each **extended in place**
  with 16-18 new checks across 13 new tests apiece, following the same
  structural template (basic correctness, upper-bits preservation,
  the width==data==8 boundary restated per mnemonic's own CCR shape,
  a mnemonic-specific flag test, sibling-size non-misdecode, and
  determinism).
- Every other pre-R0258 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — no new executables (all eight files extended, not
  forked); only the `verify` target's own `COMMENT` acceptance-range
  wording updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_asl
build/test_cpu_asr
build/test_cpu_lsl
build/test_cpu_lsr
build/test_cpu_rol
build/test_cpu_ror
build/test_cpu_roxl
build/test_cpu_roxr
```
