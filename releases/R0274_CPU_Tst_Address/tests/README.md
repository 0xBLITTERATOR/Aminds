# R0274 — Test Assets

- `tests/machine/test_cpu_tst.c` (repository root) — **20 new tests
  EXTENDED IN PLACE**. Covers `TST.B/.W/.L <ea>` across all seven
  data-alterable addressing forms: a full battery on the AI form at
  `.L` (basic correctness, Z-for-exact-zero, V/C unconditionally
  cleared reused verbatim, X left untouched, a single fallible
  destination read tested, full isolation via poisoning PLUS an
  explicit memory-unchanged confirmation, system byte unaffected,
  does-not-misdecode-the-Dn-form, determinism), one basic-correctness
  test each for the remaining six forms at `.L`, and a compact
  basic-plus-misdecode pair at `.B` and `.W`.
- Every other pre-R0274 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all twenty-one new opcode values (zero
  hits), including confirming the pre-existing R0260 regression test
  for TST's own still-illegal An-direct mode remains untouched and
  correct.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_tst` extended,
  not forked) — only the `verify` target's own descriptive `COMMENT`/
  echo string updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_tst
```
