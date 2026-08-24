# R0362 — Host-Side Validation Report

Date: 2026-08-24 · Host: Debian trixie ARM64, GCC, CMake

- `cmake --build build --target timed68k`: **ALL CHECKS PASSED**.
  20/20 lines, each exactly "Amind Rulez!!\n"; nineteen intervals, all
  within tolerance, worst error **8 colour clocks in 7,093,790**
  (2.3 ppm); guest halted through STOP.
- Totals: 26,916,013 instructions, 134,782,605 colour clocks,
  **38.000 s of Amiga time**, 80.97 s of wall clock →
  **0.469× real Amiga speed** on this host (reported, not asserted).
- `cmake --build build --target verify`: unchanged, 119/119, zero
  warnings, zero failures.
- Zero-diff: the entire machine model untouched.
