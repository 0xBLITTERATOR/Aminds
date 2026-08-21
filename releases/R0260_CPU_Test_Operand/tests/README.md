# R0260 — Test Assets

- `tests/machine/test_cpu_tst.c` (repository root) — **NEW FILE**. 63
  checks across 28 tests covering `TST.B/.W/.L Dn`: per size, basic
  correctness, "does not modify the destination" (the single most
  important property this Release establishes), N/Z from the tested
  width only (including a deliberately adversarial "untested bits are
  nonzero" case for `.B`/`.W`), V/C unconditionally cleared, X
  unaffected, system-byte preservation, full-register-file isolation,
  sibling-size non-misdecode (plus memory-destination-form rejection
  for `.B`), and determinism. See `specs/validation_strategy.md` for
  the full per-test design rationale.
- Every pre-R0260 test file (repository root) — deliberately **not**
  modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_tst`), wired
  into `enable_testing()`/`add_test` and the `verify` target's own
  `COMMAND`/`COMMENT`/`DEPENDS` sections.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_tst
```
