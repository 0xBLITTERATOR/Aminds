# R0241 — Test Assets

- `tests/machine/test_cpu_lea.c` (repository root) — **new file**. 45
  checks across 27 tests covering `LEA <ea>,An` at all seven valid
  addressing submodes (AI, DI, IX, AW, AL, PCDI, PCIX): return/pc
  advance per submode, correct address computation, the CCR-untouched
  proof (unique to this Release), A7 aliasing in both its distinct
  roles (source, destination), extension-word/address-word
  read-failure behavior, non-collision regressions between sibling
  submodes, and determinism.
- Every pre-R0241 test file (repository root) — deliberately **not**
  modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — new `test_cpu_lea` executable target, new
  `add_test`, new `verify` target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_lea
```
