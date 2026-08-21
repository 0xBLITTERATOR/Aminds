# R0225 — Test Assets

- `tests/machine/test_cpu_addq.c` (repository root) — **new file**, new
  mnemonic. 44 checks covering basic arithmetic, the quick-data field's
  "0 means 8" encoding rule (verified against the raw opcode bit
  pattern), register-field extraction/isolation, N/Z boundaries, the
  reachable V/C boundary facts (three rows, not ADD's own four - the
  fourth is structurally unreachable, proven by a dedicated
  boundary-sweep regression), X mirroring C, system-byte isolation,
  five misdecode regressions (ADDQ-to-An, ADDQ.B, ADDQ.W, SUBQ.L, and
  an ADDQ.L `<ea>`-shaped opcode), determinism and repeatability.
- Every pre-R0225 test file (repository root) — deliberately **not**
  modified. All continuing to pass unmodified, with zero-line `git
  diff`s, is the regression proof that ADDQ.L's new dispatch table row
  doesn't disturb any unrelated instruction.
- `tests/check_no_dynamic_allocation.sh` (repository root, unchanged
  since R0002) — already covers `src/machine/`, no changes needed.
- `CMakeLists.txt` — new `test_cpu_addq` executable target, `add_test`
  registration, and `verify` custom-target wiring (echo line, command,
  and `DEPENDS` entry).

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_addq
```
