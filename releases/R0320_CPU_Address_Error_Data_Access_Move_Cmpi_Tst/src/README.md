# R0320 — Source Contribution

- `src/machine/am_cpu.c` — 56 existing handlers (`handle_move_b_*`/
  `handle_move_w_*`/`handle_move_l_*` remaining forms - Postincrement,
  Predecrement, Displacement, Indexed, Absolute Word/Long, PC-relative
  - plus `handle_cmpi_*`, `handle_tst_*` memory-form functions)
  converted to the R0311 wrapper pattern via the scripted transform.
  No new functions added.
- `tests/machine/test_cpu_address_error_move_cmpi_tst.c` — **NEW
  FILE**, 15 checks across 6 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_move_cmpi_tst`), wired into
  `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0320 test file are **not** modified by this Release.
