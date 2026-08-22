# R0278 — Test Assets

- `tests/machine/test_cpu_roxl.c` (repository root) — **15 new tests
  EXTENDED IN PLACE**. Covers `ROXL.W <ea>` across all seven data-
  alterable addressing forms: a full battery on the AI form (basic
  correctness with explicit write-back confirmation, the old X value
  genuinely consumed as an input, the new X = C output relationship,
  V unconditionally clear, a single fallible destination read tested,
  full isolation via poisoning, system byte unaffected, does-not-
  misdecode-the-adjacent-direction-bit-or-type-field, determinism),
  one basic-correctness test each for the remaining six forms.
- `tests/machine/test_cpu_roxr.c` (repository root) — **15 new tests
  EXTENDED IN PLACE**, the same structure with ROXR's own right-
  rotate-through-extend case in place of ROXL's own left-rotate case.
- Every other pre-R0278 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all fourteen new opcode values (zero
  hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_roxl`/
  `test_cpu_roxr` each extended, not forked) — only the `verify`
  target's own descriptive `COMMENT`/echo strings updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_roxl
build/test_cpu_roxr
```
