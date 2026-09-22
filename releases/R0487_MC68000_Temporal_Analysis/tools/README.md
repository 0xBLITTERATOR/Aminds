# R0487 tools — the CPU-side instruments

Research only; no `src/` change. Base commit `63c8e47f`.

- `run_cpucnt.c` — a harness over the public machine API and the bus trace
  (`am_bus_trace_attach`, R0396's instrument). For a frame window it counts
  steps; STOP steps (a step that advanced exactly one CCK with the CPU
  stopped before and after it — the waking interrupt-entry step is not one);
  the CPU bus cycles **actually granted** (`AM_BUS_TRACE_CYCLE` records,
  drained after every step, dropped count checked); how many of them read a
  custom register, VPOSR/VHPOSR ($DFF004/$DFF006) or DMACONR ($DFF002), or
  wrote a custom register; each cycle's access class (ARBITRATED /
  UNCONDITIONED / ESYNC); and the grant-loop clocks (parity waits, steals).
  *Revision 1 summed the documented `r + w` (`last_instruction_timing`),
  which ADR-0015 D5(iii) makes an upper bound; it over-counted by 3–11 %.*
  Build: `src/machine/{am_cpu,am_memory,am_timing,am_chipset,am_cia,
  am_kbd_model,am_pointing_model,am_drive,am_bus,am_machine}.c` (every
  `src/machine` source except the research-only `am_engine_profile.c`) +
  `run_cpucnt.c`, `-std=c17 -O2 -DNDEBUG -I include`; run
  `run_cpucnt <rom> <adf> <frames> <from_frame>`.
- `ks_screen_gprof_flat.txt`, `ks_screen_gprof_lines.txt` — the complete
  `gprof -b -p` and `gprof -b -l -p` outputs (two merged passes, `-O3 -g -pg`,
  `tools/research/run_guest_perf.c` with `moncontrol()` on frames 3500–4500 of
  Kickstart 1.3 + `Wb13_1.adf`; 5.56 s sampled including `_init`) that §7.3
  aggregates at both attribution levels; the `gmon.sum` behind them is in the
  session's scratch directory, not committed, as for R0484/R0485.
