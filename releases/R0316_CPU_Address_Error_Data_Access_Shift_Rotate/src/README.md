# R0316 — Source Contribution

- `src/machine/am_cpu.c` — 56 existing handlers (`handle_asl_*`,
  `handle_asr_*`, `handle_lsl_*`, `handle_lsr_*`, `handle_rol_*`,
  `handle_ror_*`, `handle_roxl_*`, `handle_roxr_*` memory-form
  functions) converted to the R0311 wrapper pattern via the corrected
  scripted transform. No new functions added.
- `tests/machine/test_cpu_address_error_shift_rotate.c` — **NEW
  FILE**, 17 checks across 7 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_shift_rotate`), wired into
  `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0316 test file are **not** modified by this Release.
