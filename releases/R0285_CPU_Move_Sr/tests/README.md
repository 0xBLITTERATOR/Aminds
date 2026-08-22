# R0285 — Test Assets

- `tests/machine/test_cpu_move_sr.c` (repository root) — **NEW FILE,
  40 checks across 18 test functions**. Covers `MOVE <ea>,SR` across
  all twelve addressing forms: a full battery on the AI form (basic
  correctness, the full-16-bit-sr differentiator, self-demotion out
  of Supervisor mode, fallible read, adjacency against the CCR-shaped
  sibling, Privilege Violation with full frame verification,
  determinism), one basic-correctness test each for the remaining
  eleven forms.
- Every other pre-R0285 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all twelve new opcode values.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_move_sr`) —
  added to `add_executable`, `add_test`, and the `verify` target's
  own `COMMAND`/`DEPENDS`/`COMMENT` lists. R0284's own `<ea>`-in-echo-
  string shell-escaping lesson was applied proactively (plain "ea"
  used), avoiding a repeat of that build failure.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_move_sr
```
