# R0284 — Test Assets

- `tests/machine/test_cpu_move_ccr.c` (repository root) — **NEW
  FILE, 36 checks across 18 test functions**. Covers `MOVE <ea>,CCR`
  across all twelve addressing forms: a full battery on the AI form
  (basic correctness, CCR replaced not combined, system byte
  unaffected, fallible read, full isolation, does-not-misdecode-the-
  adjacent-Dn-form, determinism), one basic-correctness test each for
  the remaining eleven forms (Dn, An, PI, PD, DI, IX, AW, AL, PCDI,
  PCIX, IMM).
- Every other pre-R0284 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all twelve new opcode values.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_move_ccr`) —
  added to `add_executable`, `add_test`, and the `verify` target's
  own `COMMAND`/`DEPENDS`/`COMMENT` lists. One authoring bug (a
  literal `<ea>` in an echo string, interpreted as shell redirection)
  caught on the first build and corrected.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_move_ccr
```
