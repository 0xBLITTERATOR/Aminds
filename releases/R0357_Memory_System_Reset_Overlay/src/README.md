# R0357 — Source Changes

- include/aminds/am_memory.h — the overlay field (full contract in its
  doc comment), am_memory_set_overlay, init/reset doc updates.
- src/machine/am_memory.c — resolve_timed_cycle (the overlay lives in
  the TIMED resolver only - U10 by construction), path_word_read/write
  carrying the timed/storage distinction, reset asserts, set_overlay.
- src/machine/am_cpu.c — handle_reset's four-line overlay re-assertion
  (U9), nothing else (verified by diff inspection at Gate 4).
- Five test files (see tests/README.md).

Zero-diff: am_bus.*, am_timing.*, am_chipset.*, am_machine.*,
am_cpu.h, am_status.h, CMakeLists.txt, src/hal/**, src/bootstrap/**,
every other release folder, the state files.
