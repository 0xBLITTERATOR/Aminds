# R0275 — Test Assets

- `tests/machine/test_cpu_asl.c` (repository root) — **14 new tests
  EXTENDED IN PLACE**. Covers `ASL.W <ea>` across all seven data-
  alterable addressing forms: a full battery on the AI form (basic
  correctness with explicit write-back confirmation, V/C-both-set and
  V-clear-when-sign-stable boundaries reused verbatim, a single
  fallible destination read tested, full isolation via poisoning,
  system byte unaffected, does-not-misdecode-the-adjacent-direction-
  bit, determinism), one basic-correctness test each for the
  remaining six forms.
- `tests/machine/test_cpu_asr.c` (repository root) — **14 new tests
  EXTENDED IN PLACE**, the same structure with ASR's own sign-
  extension and V-always-clear boundaries in place of ASL's own.
- Every other pre-R0275 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for all fourteen new opcode values (zero
  hits).
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **no new executables** (`test_cpu_asl`/
  `test_cpu_asr` each extended, not forked) — only the `verify`
  target's own descriptive `COMMENT`/echo strings updated.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_asl
build/test_cpu_asr
```
