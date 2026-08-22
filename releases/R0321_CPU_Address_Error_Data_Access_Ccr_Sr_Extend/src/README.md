# R0321 — Source Contribution

- `src/machine/am_cpu.c` — 32 existing handlers (`handle_move_ccr_*`,
  `handle_move_sr_*` including `handle_move_sr_dest_*`,
  `handle_addx_*`, `handle_subx_*`, `handle_cmpm_*`, `handle_unlk`
  memory-form functions) converted to the R0311 wrapper pattern via
  the scripted transform. No new functions added.
- `tests/machine/test_cpu_address_error_ccr_sr_extend.c` — **NEW
  FILE**, 18 checks across 8 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_ccr_sr_extend`), wired into
  `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0321 test file are **not** modified by this Release.

`movem_w_er_transfer` and its five sibling helper functions are
deliberately **not** touched by this Release - see the Release
Document, Section 2, for the full reasoning.
