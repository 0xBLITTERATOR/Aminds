# R0356 — Source Changes

- include/aminds/am_bus.h — am_bus_access_class_t; am_bus_cpu_cycle
  gains cls; the U5 counting rationale documented at the enum.
- src/machine/am_bus.c — cls validated as width is; the eligibility
  loop runs only for ARBITRATED; the grant is one engine for both.
- src/machine/am_memory.c — the window table carries ADR-0016 D1's
  class column; each cycle passes its window's class (one cycle, one
  class - the R0355 per-byte seam does not split a cycle's class).
- include/aminds/am_memory.h — the interim-posture paragraph replaced
  by the delivered class posture (the one edit the spec put in scope).

Zero-diff: am_cpu.*, am_timing.*, am_chipset.*, am_machine.*,
am_status.h, src/hal/**, src/bootstrap/**, CMakeLists.txt, every other
release folder, the state files.
