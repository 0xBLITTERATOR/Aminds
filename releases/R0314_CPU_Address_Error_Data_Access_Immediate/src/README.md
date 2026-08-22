# R0314 — Source Contribution

- `src/machine/am_cpu.c` — 70 existing handlers (`handle_addi_*`,
  `handle_subi_*`, `handle_andi_*`, `handle_ori_*`, `handle_eori_*`
  memory-form functions) converted to the R0311 wrapper pattern via
  the same scripted transform proven at R0312/R0313. No new functions
  added.
- `tests/machine/test_cpu_address_error_immediate.c` — **NEW FILE**,
  19 checks across 8 test functions.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_immediate`), wired into `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
pre-R0314 test file are **not** modified by this Release.
