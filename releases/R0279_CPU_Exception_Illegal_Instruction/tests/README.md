# R0279 — Test Assets

- `tests/machine/test_cpu_exception.c` (repository root) — **NEW
  FILE, 18 tests**. Covers `am_cpu_raise_exception` directly (8
  tests: basic correctness, exact push order/offsets, Supervisor/
  Trace/CCR-preservation, explicit-ssp-targeting from simulated user
  mode, vector-read failure, PC-push failure, determinism), the real
  `ILLEGAL` opcode end-to-end (4 tests, including a regression check
  that TRAP #0 still returns `AM_ERROR_OPCODE_NOT_IMPLEMENTED`
  unchanged), `RTE` (5 tests: basic restore, SR-pop failure, PC-pop
  failure, full isolation, determinism), and a full `ILLEGAL`-then-
  `RTE` round trip (1 test).
- Every other pre-R0279 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for both new opcode literals (`0x4AFC`,
  `0x4E73`), zero hits.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_exception`,
  unlike every R0269-R0278 Release which extended an existing file)
  — added to `add_executable`, `add_test`, and the `verify` target's
  own `COMMAND`/`DEPENDS`/`COMMENT` lists.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_exception
```
