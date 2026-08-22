# R0288 — Test Assets

- `tests/machine/test_cpu_jmp_jsr.c` (repository root) — **NEW FILE,
  51 checks across 23 test functions**. Covers `JMP <ea>` (full
  battery on AI: pc set directly not added, sr/registers unaffected,
  determinism; one basic test each for the remaining six forms, plus
  a dedicated extension-word-read-failure test) and `JSR <ea>` (full
  battery on AI: basic correctness, correct return-address
  arithmetic, `usp`-vs-`ssp` current-mode behavior, fallible-push
  handling, sr/registers unaffected, determinism; one basic test each
  for the remaining six forms, each also confirming per-form return-
  address arithmetic), plus a JSR-then-RTS round-trip test.
- Every other pre-R0288 test file (repository root) — deliberately
  **not** modified; confirmed via an exhaustive collision grep across
  the entire test tree for the full `0x4E80`-`0x4EFF` range.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — **one new executable** (`test_cpu_jmp_jsr`) —
  added to `add_executable`, `add_test`, and the `verify` target's
  own `COMMAND`/`DEPENDS`/`COMMENT` lists.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_jmp_jsr
```
