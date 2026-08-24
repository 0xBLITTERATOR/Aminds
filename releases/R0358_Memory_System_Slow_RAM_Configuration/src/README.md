# R0358 — Source Changes

- include/aminds/am_memory.h — AM_MEMORY_SLOW_SIZE/BASE, the slow[]
  window with the ratification's motivation in its doc comment, the
  ~1.25 MiB size note.
- src/machine/am_memory.c — AM_MEMORY_REGION_SLOW; the configured
  table row (cited to F-M1, ADR-0016 D1/D7, and the ratification);
  storage byte helpers and the sextet's new storage_writable gate
  (chip or slow - ROM stays load_rom-only).
- Test files per tests/README.md.

Zero-diff: am_cpu.*, am_bus.*, am_timing.*, am_chipset.*,
am_machine.*, am_status.h, CMakeLists.txt, memfault.h/.c, src/hal/**,
src/bootstrap/**, every other release folder.
