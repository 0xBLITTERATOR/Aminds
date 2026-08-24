# R0366 — Host-Side Validation Report

Date: 2026-08-24 · Host: aarch64 Linux VM on Apple silicon, GCC 14.2

- The new test against **R0365**: 3 CHECK(S) FAILED — the hole
  demonstrated, not argued.
- The new test against **R0366**: ALL CHECKS PASSED.
- Debug `verify`: **25,362 [PASS] / 0 [FAIL]**, exit 0, zero warnings.
- Release build: zero warnings; `ctest` **121/121**.
- `k_opcode_table` still byte-identical to `HEAD`.
- Zero-diff on every protected file.
- Cost of the check, R0362's timed guest, Release, 26,916,013
  instructions: 0.773 s before → 0.755 / 0.755 / 0.757 s after
  (49.139x → 50.32x / 50.34x / 50.19x). Inside run-to-run variance:
  **the guarantee is free.**
