# R0286 — Test Assets

- `tests/machine/test_cpu_move_sr.c` (repository root) — **extended
  in place, 13 new tests** in a new "MOVE SR,<ea> (destination forms,
  R0286)" section: a full battery on the AI form (basic write-and-
  verify of the full sr word, a direct contrast test confirming
  unprivileged execution with Supervisor clear, no-CCR-effect,
  fallible-write, adjacency against the CLR-shaped sibling,
  determinism), a dedicated upper-16-bits-preserved test for Dn, and
  one basic-correctness test each for the remaining six memory forms
  (PI, PD, DI, IX, AW, AL).
- Every other pre-R0286 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all eight new opcode values.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no changes** — `test_cpu_move_sr` is already
  registered from R0285; this Release only extends its own existing
  source file.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_move_sr
```
