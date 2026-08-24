# R0355 — Host-Side Validation Report

Date: 2026-08-24 · Host: Linux ARM64 (dev machine), GCC, CMake

- Full build: PASS, zero warnings (`-Wall -Wextra -Werror`, plus the
  new `-Wframe-larger-than=4500000` guard over the test tree).
- `ctest`: **118/118 suites PASS** (117 pre-existing incl. the 62
  migrated, + test_memory_map).
- `cmake --build build --target verify`: PASS end to end — repository
  verification, all suites, check_no_dynamic_allocation.sh,
  check_bus_discipline.sh.
- Zero-diff audit (spec Sec 8): protected files show an empty diff;
  changes confined to am_memory.h/.c, CMakeLists.txt, tests/machine/.
- Stale-text audit: no remaining present-tense claims of the 1 KB
  store or the retired range check in the test tree (8 deliberate
  past-tense historical notes kept).
- Enumeration evidence: 59 failing suites / 700 functions / 1,410
  assertions measured before migration; 0 after.
