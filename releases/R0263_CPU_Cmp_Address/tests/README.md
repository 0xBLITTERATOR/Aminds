# R0263 — Test Assets

- `tests/machine/test_cpu_cmpa.c` (repository root) — **NEW FILE**.
  91 checks across 36 tests covering `CMPA.W/.L <ea>,An`: one basic
  correctness test per source addressing form (confirming An is
  UNCHANGED), source (not result) sign-extension, the full-32-bit-width
  word-form flag question, CMP's own V-flag boundary reused verbatim,
  the same-register postincrement-ordering question, an explicit
  does-not-write-back test, full-register-file isolation, A7 aliasing
  in both roles/modes, sibling-size/ordinary-CMP non-misdecode, and
  determinism.
- `tests/machine/test_cpu_cmp.c` (repository root) — **12 tests
  UPDATED IN PLACE**. Previously asserted CMPA-shaped opcodes were
  rejected as not-implemented; now updated to assert CMPA's own real
  effect, mirroring R0261's/R0262's own `test_cpu_move.c`/
  `test_cpu_add.c`/`test_cpu_sub.c` precedent.
- `tests/machine/test_cpu_eor.c` (repository root) — **22 tests
  UPDATED IN PLACE**, the same treatment. Discovered only after the
  first post-fix `verify` run still failed, since Gate 0 research had
  not flagged this file as a candidate (see
  `specs/validation_strategy.md`'s own "Discovery note").
- Every other pre-R0263 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_cmpa`), wired
  into `enable_testing()`/`add_test` and the `verify` target's own
  `COMMAND`/`COMMENT`/`DEPENDS` sections.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmpa
build/test_cpu_cmp
build/test_cpu_eor
```
