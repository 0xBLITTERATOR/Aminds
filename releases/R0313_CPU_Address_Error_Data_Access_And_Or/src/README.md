# R0313 — Source Contribution

- `src/machine/am_cpu.c` — 63 existing handlers (`handle_and_*` and
  `handle_or_*` memory-form functions) converted to the R0311 wrapper
  pattern via the same scripted transform proven at R0312. No new
  functions added.
- `tests/machine/test_cpu_address_error_and_or.c` — **NEW FILE**, 21
  checks across 7 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_and_or`), wired into `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0313 test file are **not** modified by this Release.
