# R0245 — Test Assets

- `tests/machine/test_cpu_asl.c` (repository root) — **new file**. 21
  checks covering `ASL.L #<data>,Dn`: return/pc, basic shift, the
  "field 0 means 8" convention, register-field isolation, N/Z
  boundaries, V-and-C-both-set-together proof (unlike ADDQ), V-clear
  proof, system-byte isolation, a non-collision regression against
  ASR's own real opcode, and determinism.
- `tests/machine/test_cpu_asr.c` (repository root) — **new file**. 18
  checks covering `ASR.L #<data>,Dn`, substituting the
  sign-extension proof and the always-clear-V proof for ASL's own
  overflow tests.
- Every other pre-R0245 test file (repository root) — deliberately
  **not** modified.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — two new executable targets, two new `add_test`
  entries, new `verify` target wiring.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_asl
build/test_cpu_asr
```
