# R0356 — Test Strategy

No new suite. Two suites extended:

- test_machine_timed_bus.c: both direct am_bus_cpu_cycle call sites
  pass AM_BUS_ACCESS_ARBITRATED (the R0352 behaviour, unchanged); the
  argument-validation test gains the (am_bus_access_class_t)7 probe
  beside the width probe (C7 - rejected, never defaulted or clamped).
- test_memory_map.c group 8: the four-way odd-slot class matrix (ROM 2,
  CIA 2, chip 3, custom registers 3 CCK) with R0355's scheduled-expiry
  trail kept; the U5 direct observable (an UNCONDITIONED grant
  increments cpu_word_cycles); the no-re-phase observation (an
  UNCONDITIONED cycle can end on an odd slot). New group 9: the U5
  machine-level observable - one am_machine_step of NOP fetched from
  ROM costs exactly 2 CCK.

Run: cmake --build build --target verify (118 suites + checks).
