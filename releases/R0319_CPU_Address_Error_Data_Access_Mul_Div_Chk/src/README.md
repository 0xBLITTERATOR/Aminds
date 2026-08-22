# R0319 — Source Contribution

- `src/machine/am_cpu.c` — 45 existing handlers (`handle_mulu_*`,
  `handle_muls_*`, `handle_divu_*`, `handle_divs_*`, `handle_chk_*`
  memory-form functions) converted to the R0311 wrapper pattern via
  the scripted transform. No new functions added.
- `tests/machine/test_cpu_address_error_mul_div_chk.c` — **NEW
  FILE**, 18 checks across 7 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_mul_div_chk`), wired into
  `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0319 test file are **not** modified by this Release.
