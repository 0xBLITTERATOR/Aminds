# R0317 — Source Contribution

- `src/machine/am_cpu.c` — 90 existing handlers (`handle_cmp_*`,
  `handle_movea_*`, `handle_adda_*`, `handle_suba_*`, `handle_cmpa_*`
  memory-form functions) converted to the R0311 wrapper pattern via
  the scripted transform. No new functions added.
- `tests/machine/test_cpu_address_error_read_only.c` — **NEW FILE**,
  18 checks across 7 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_read_only`), wired into `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0317 test file are **not** modified by this Release.
