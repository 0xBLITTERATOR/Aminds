# R0267 — Test Assets

- `tests/machine/test_cpu_cmpi.c` (repository root) — **NEW FILE**.
  61 checks across 20 tests covering `CMPI.B/.W/.L <ea>`: a full
  battery on the AI form at `.L` (basic correctness, does-not-write-
  back, CMP's own V-flag boundary reused verbatim, two independently
  tested fallible reads, full isolation via poisoning, system byte
  unaffected, does-not-misdecode-the-Dn-form, determinism), one
  basic-correctness test each for the remaining six forms at `.L`
  (with a dedicated extension-word-ordering proof on the DI form),
  and a compact basic-plus-misdecode pair at `.B` and `.W`.
- Every other pre-R0267 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all twenty-one new opcode values (zero
  hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_cmpi`), wired
  into `enable_testing()`/`add_test` and the `verify` target's own
  `COMMAND`/`COMMENT`/`DEPENDS` sections.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_cmpi
```
