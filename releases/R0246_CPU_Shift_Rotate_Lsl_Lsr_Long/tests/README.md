# R0246 — Test Assets

- `tests/machine/test_cpu_lsl.c` (repository root) — **new file**. 19
  checks covering `LSL.L #<data>,Dn`: return/pc, basic shift, the
  "field 0 means 8" convention, register-field isolation, N/Z
  boundaries, V-always-clear proof using the exact operand that sets V
  for ASL, system-byte isolation, non-collision regressions against
  LSR's own and ASL's own real opcodes, and determinism.
- `tests/machine/test_cpu_lsr.c` (repository root) — **new file**. 20
  checks covering `LSR.L #<data>,Dn`, substituting the zero-fill proof
  (contrasted against ASR's own sign-extension) and the
  always-clear-V/N proofs.
- Every other pre-R0246 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — two new executable targets, two new `add_test`
  entries, new `verify` target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_lsl
build/test_cpu_lsr
```
