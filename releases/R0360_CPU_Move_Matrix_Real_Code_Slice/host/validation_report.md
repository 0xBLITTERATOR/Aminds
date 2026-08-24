# R0360 — Host-Side Validation Report

Date: 2026-08-24 · Host: Linux ARM64 (dev machine), GCC, CMake

- Full build: PASS, zero warnings (-Wall -Wextra -Werror).
- cmake --build build --target verify: PASS - 118/118 suites plus the
  repository, no-dynamic-allocation and bus-discipline checks.
- Static decode audit of R0359's two unmodified binaries: 46 undecoded
  instructions / 23 distinct opcodes BEFORE, 0 / 0 AFTER.
- Access-count cross-check: 8/8 MATCH rows (measured bus cycles equal
  the published UM cells; no exception-list entries).
- Zero-diff audit: protected files untouched.
