# R0269 — Test Assets

- `tests/machine/test_cpu_addi.c` (repository root) — **20 new tests
  EXTENDED IN PLACE**. Covers `ADDI.B/.W/.L <ea>` across all seven
  data-alterable addressing forms: a full battery on the AI form at
  `.L` (basic correctness with explicit write-back confirmation, ADD's
  own V/C boundary reused verbatim, X-mirrors-C, two independently
  fallible reads each tested separately, full isolation via poisoning,
  system byte unaffected, does-not-misdecode-the-Dn-form, determinism),
  one basic-correctness test each for the remaining six forms at `.L`,
  and a compact basic-plus-misdecode pair at `.B` and `.W`.
- Every other pre-R0269 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all twenty-one new opcode values (zero
  hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_addi` extended,
  not forked) — only the `verify` target's own descriptive `COMMENT`/
  echo string updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addi
```
