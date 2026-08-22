# R0283 — Test Assets

- `tests/machine/test_cpu_move_usp.c` (repository root) — **NEW
  FILE, 22 checks across 9 test functions**. Covers `MOVE An,USP` and
  `MOVE USP,An`: basic register-to-register correctness, `reg==7`
  (A7) resolving to `ssp`, Privilege Violation for each direction
  (target left untouched, pushed pc equal to the instruction's own
  unadvanced address), determinism per direction, and a round-trip
  test confirming the pair are exact inverses.
- Every other pre-R0283 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for the `0x4E60`-`0x4E6F` range (zero hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_move_usp`) —
  added to `add_executable`, `add_test`, and the `verify` target's
  own `COMMAND`/`DEPENDS`/`COMMENT` lists.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_move_usp
```
