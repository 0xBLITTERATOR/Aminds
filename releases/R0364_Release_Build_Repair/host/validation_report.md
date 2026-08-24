# R0364 — Host-Side Validation Report

Date: 2026-08-24 · Host: aarch64 Linux VM on Apple silicon, GCC 14.2

- `-DCMAKE_BUILD_TYPE=Release` from a clean tree: **compiles, 0 errors,
  0 warnings** (previously: hard failure).
- Release `ctest`: **119/119 pass**.
- Default (Debug) `verify`: unchanged, 119/119, zero warnings.
- Zero-diff: one statement in one test file; the machine model and
  every other file untouched.
