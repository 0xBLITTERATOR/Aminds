# R0262 — Test Assets

- `tests/machine/test_cpu_adda.c` (repository root) — **NEW FILE**.
  95 checks across 35 tests covering `ADDA.W/.L <ea>,An`: one basic
  correctness test per source addressing form, source (not result)
  sign-extension, the same-register postincrement-ordering question,
  no-flags-at-all, full-register-file isolation, A7 aliasing in both
  roles/modes, sibling-size/ordinary-ADD non-misdecode, and
  determinism.
- `tests/machine/test_cpu_suba.c` (repository root) — **NEW FILE**.
  The same 95-check/35-test structure, adapted for subtraction.
- `tests/machine/test_cpu_add.c` (repository root) — **25 tests
  UPDATED IN PLACE**. Previously asserted ADDA-shaped opcodes were
  rejected as not-implemented; now updated to assert ADDA's own real
  effect, mirroring R0261's own `test_cpu_move.c` precedent. Several
  affected tests carry a misleading "misdecode_movea" name (a
  historical copy-paste artifact) despite genuinely testing ADDA's own
  encoding - identified by opcode-constant value, not by name.
- `tests/machine/test_cpu_sub.c` (repository root) — **25 tests
  UPDATED IN PLACE**, the same treatment for SUBA.
- Every other pre-R0262 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **two new executables** (`test_cpu_adda`,
  `test_cpu_suba`), wired into `enable_testing()`/`add_test` and the
  `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS` sections.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_adda
build/test_cpu_suba
build/test_cpu_add
build/test_cpu_sub
```
