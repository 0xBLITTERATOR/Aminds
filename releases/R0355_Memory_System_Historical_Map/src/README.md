# R0355 — Source Changes

Live sources (never copied here, per repository convention):

- include/aminds/am_memory.h — the historical-map contract: the two
  storage windows, the retired range check, the load_rom contract, the
  storage sextet's Sec 24.2 controlled redefinition (ADR-0016 U8).
- src/machine/am_memory.c — the normative window table (one commented
  row per ADR-0016 D1 row), the per-cycle masked resolver, per-byte
  word transfers, the timed six, the storage sextet, am_memory_load_rom.
- tests/machine/memfault.h/.c — the injection harness (test-local).
- tests/machine/test_memory_map.c — the new suite.
- CMakeLists.txt — test_memory_map, MEMFAULT_SUITES, the frame guard.
- 62 migrated test files — docs/migration_catalog.md.

Zero-diff (spec Sec 8, verified at Gate 4): am_cpu.*, am_bus.*,
am_timing.*, am_chipset.*, am_status.h, am_machine.*, src/hal/**,
src/bootstrap/**, docs/**, every other release folder, the state files.
