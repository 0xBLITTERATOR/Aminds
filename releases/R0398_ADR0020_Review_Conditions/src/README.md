# R0398 — Source Changes

- `include/aminds/am_machine.h` — the lifetime contract, the corrected
  `.rodata` reason, the justification for `name`'s bound of 24 and its
  one host-silent NUL edge, and the newly reachable failure documented.
- `include/aminds/am_timing.h` — the dangling macro reference retired.
- `src/hal/rpi4/mmu.h`, `src/hal/rpi4/main.c` — the size corrected from
  1,310,912 to 1,310,928, and **two static assertions** so the figure
  cannot rot again: one pinning the number both comments state, one
  pinning the bound ADR-0016 C10 actually depends on.

No API, struct or behaviour change.
