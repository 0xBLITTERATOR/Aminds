# R0264 — Test Assets

- `tests/machine/test_cpu_clr.c` (repository root) — **20 new tests
  EXTENDED IN PLACE**. Covers `CLR.B/.W/.L <ea>` across all seven
  data-alterable addressing forms: a full battery on the AI form at
  `.L` (basic correctness, clears-regardless-of-prior-value, V/C
  cleared, X unaffected in both states, system byte unaffected, the
  read-failure test with its own explicit black-box-limitation note,
  targets-correct-memory-only, does-not-misdecode-the-Dn-form,
  determinism), one basic-correctness test each for the remaining six
  forms at `.L`, and a compact basic-correctness-plus-misdecode pair
  at `.B` and `.W`.
- `tests/machine/test_cpu_not.c` (repository root) — **20 new tests
  EXTENDED IN PLACE**, the same structure adapted for NOT's own
  genuine read-modify-write complement.
- Every other pre-R0264 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all forty-two new opcode values (zero
  hits) rather than assumed unaffected.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_clr`/
  `test_cpu_not` extended, not forked) — only the `verify` target's
  own descriptive `COMMENT`/echo strings updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_clr
build/test_cpu_not
```
