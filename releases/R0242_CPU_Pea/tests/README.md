# R0242 — Test Assets

- `tests/machine/test_cpu_pea.c` (repository root) — **new file**. 42
  checks across 25 tests covering `PEA <ea>` at all seven valid
  addressing submodes (AI, DI, IX, AW, AL, PCDI, PCIX): return/pc
  advance per submode, correct address computation and push, the
  CCR-untouched proof, the `PEA (A7)` source/destination-independence
  proof, the genuinely new push-failure behavior, extension-word/
  address-word read-failure behavior, non-collision regressions
  between sibling submodes, and determinism.
- Every pre-R0242 test file (repository root) — deliberately **not**
  modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — new `test_cpu_pea` executable target, new
  `add_test`, new `verify` target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_pea
```
