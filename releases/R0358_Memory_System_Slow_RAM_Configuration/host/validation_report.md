# R0358 — Host-Side Validation Report

Date: 2026-08-24 · Host: Linux ARM64 (dev machine), GCC, CMake

- Full build: PASS, zero warnings; the three frame-guard trips
  (5,243,360-5,243,664 bytes vs the 4,500,000 guard) resolved by
  static conversion, guard unchanged.
- ctest: 118/118 suites PASS.
- cmake --build build --target verify: PASS end to end.
- Zero-diff audit: protected files untouched; changed set exactly the
  spec Sec 6 expected list.
