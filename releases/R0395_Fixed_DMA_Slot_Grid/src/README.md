# R0395 — Source Changes

- `include/aminds/am_chipset.h` — `am_slot_class_t`,
  `am_chipset_slot_class`, `am_chipset_slot_is_cpu_eligible`.
- `src/machine/am_chipset.c` — the grid, carrying F-13's resolution,
  H-5's arithmetic and convention H-M8 at the point of use.

No behaviour changes anywhere else: nothing consumes the grid yet. It
exists so the Custom Chipset milestone starts from a checked table.
