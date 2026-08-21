# R0272 — Test Assets

- `tests/machine/test_cpu_ori.c` (repository root) — **19 new tests
  EXTENDED IN PLACE**. Covers `ORI.B/.W/.L <ea>` across all seven
  data-alterable addressing forms: a full battery on the AI form at
  `.L` (basic correctness with explicit write-back confirmation, V/C
  unconditionally cleared reused verbatim, X left untouched, two
  independently fallible reads each tested separately, full isolation
  via poisoning, system byte unaffected, does-not-misdecode-the-Dn-
  form, determinism), one basic-correctness test each for the
  remaining six forms at `.L`, and a compact basic-plus-misdecode
  pair at `.B` and `.W`.
- Every other pre-R0272 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all twenty-one new opcode values (two
  hits, both confirmed harmless data-value literals unrelated to
  opcode dispatch).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_ori` extended,
  not forked) — only the `verify` target's own descriptive `COMMENT`/
  echo string updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_ori
```
