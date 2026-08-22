# R0289 — Test Assets

- `tests/machine/test_cpu_link_unlk.c` (repository root) — **NEW
  FILE, 26 checks across 10 test functions**. Covers `LINK`
  (basic correctness for a non-A7 register, the `An == A7` special
  case, a displacement-read-failure test, a push-failure test,
  determinism) and `UNLK` (basic correctness for a non-A7 register,
  the `An == A7` special case, a pop-failure test, determinism), plus
  a LINK-then-UNLK round-trip test for a non-A7 register. The file's
  own trailing comment explicitly documents (without asserting as a
  test) that `LINK A7` then `UNLK A7` does NOT round-trip — a real,
  hand-verified MC68000 property, not an emulation bug.
- Every other pre-R0289 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for the full `0x4E50`-`0x4E5F` range.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_link_unlk`) —
  added to `add_executable`, `add_test`, and the `verify` target's
  own `COMMAND`/`DEPENDS`/`COMMENT` lists.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_link_unlk
```
