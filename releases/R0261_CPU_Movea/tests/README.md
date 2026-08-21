# R0261 — Test Assets

- `tests/machine/test_cpu_movea.c` (repository root) — **NEW FILE**.
  94 checks across 33 tests covering `MOVEA.W/.L <ea>,An`: one basic
  correctness test per source addressing form (12 per size), plus
  no-flags-at-all, full-register-file isolation, A7 source/destination
  aliasing in both privilege modes, sibling-size/ordinary-MOVE
  non-misdecode, determinism, and (for `.W` only) the "replaces the
  entire register, not just the low word" test. See
  `specs/validation_strategy.md` for the full per-test design
  rationale.
- `tests/machine/test_cpu_move.c` (repository root) — **21 tests
  UPDATED IN PLACE**. These pre-existing tests previously asserted a
  MOVEA-shaped opcode was rejected as not-implemented; now that MOVEA
  is real, each is updated to assert its own real effect instead,
  mirroring CLR's/NOT's own R0006/R0104 precedent for this exact
  situation. A separate group of 9 similarly-named tests in the same
  file were individually confirmed to require NO change (they test
  MOVEA.B's own continued non-existence, or ordinary MOVE's own
  still-unimplemented source-An form).
- Every other pre-R0261 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_movea`), wired
  into `enable_testing()`/`add_test` and the `verify` target's own
  `COMMAND`/`COMMENT`/`DEPENDS` sections.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_movea
build/test_cpu_move
```
