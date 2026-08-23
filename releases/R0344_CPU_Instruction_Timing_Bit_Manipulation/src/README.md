# R0344 — Source Contribution

- `src/machine/am_cpu.c` — 68 new `static const am_cpu_timing_cell_t`
  constants; 68 new `timing_publish_cell(...)` calls, **62 passing
  `AM_CPU_TIMING_KIND_EXACT` and 6 passing
  `AM_CPU_TIMING_KIND_MAXIMUM`**; 68 row-gate flips (`0u → 1u`). No
  function signature changes; no new type; no new CPU state; no new
  helper (the existing `timing_publish_cell` already takes the kind as
  a parameter, so a mixed-kind batch needed no mechanism at all).
- `CMakeLists.txt` — one new executable
  (`test_cpu_timing_bit_manipulation`) added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's
  `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_access_count.c` — new function
  `test_match_rows_b10`.

`include/aminds/am_cpu.h` is **not** modified, and neither is
`tests/machine/test_cpu_timing_exposure.c`.
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_timing.h`, `src/machine/am_timing.c`,
`include/aminds/am_machine.h`, `src/machine/am_machine.c`,
`include/aminds/am_status.h`, `src/hal/**`, and `src/bootstrap/**` are
all unmodified.

No Raspberry Pi-specific code is introduced. No new addressing-mode
decoding is introduced — the 68-handler bit-manipulation dispatch
surface was already complete before this Release.
