# R0486 tools — the flush-rate instrument

`flush_counters.patch` applies to `src/machine/am_chipset.c` at `main`
**`f8e66d19`** (verified by dry-run); it adds counters at the five
`den_flush` sites — calls (empty runs included) and non-empty flushes per
site, clocks replayed, quiet clocks, the longest run — and nothing else.
`run_flush.c` drives the machine and prints the per-frame figures for a frame
window. Research only: never applied to the tree.

Build (host): `src/machine/{am_cpu,am_memory,am_timing,am_cia,am_kbd_model,
am_pointing_model,am_drive,am_bus,am_machine}.c` (every `src/machine` source
except `am_chipset.c`, replaced by the patched copy, and the research-only
`am_engine_profile.c`) + `run_flush.c`, `-std=c17 -O2 -DNDEBUG -I include`. Run:
`run_flush <rom> <adf> <frames> <from_frame>`.
