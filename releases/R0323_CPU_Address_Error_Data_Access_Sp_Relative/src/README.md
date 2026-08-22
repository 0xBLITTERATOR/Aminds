# R0323 — Source Contribution

- `src/machine/am_cpu.c` — 19 existing handlers (`handle_pea_*`,
  `handle_jsr_*`, `handle_bsr`, `handle_rts`, `handle_rtr`,
  `handle_rte`, `handle_link`) converted to the R0311 wrapper pattern
  via the scripted transform. One call site (`handle_bsr`'s own
  extension-word read) hand-reverted from an incorrectly-wrapped
  `data_read16` back to plain `am_memory_read16` - see the Release
  Document, Section 2, for the full false-positive analysis. No new
  functions added.
- `tests/machine/test_cpu_address_error_sp_relative.c` — **NEW
  FILE**, 20 checks across 7 test functions.
- `tests/machine/test_cpu_exception.c` — **CORRECTED**: one odd `ssp`
  value (used as an arbitrary out-of-range address, harmless before
  this Release) moved to the nearest even out-of-range address.
- `tests/machine/test_cpu_rtr.c` — **CORRECTED**: same class of fix,
  one odd `usp` value.
- `CMakeLists.txt` — one new executable
  (`test_cpu_address_error_sp_relative`), wired into `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target.

`include/aminds/am_cpu.h`, `src/machine/am_machine.c`,
`include/aminds/am_machine.h`, `include/aminds/am_status.h`,
`include/aminds/am_memory.h` / `src/machine/am_memory.c`, and every
OTHER pre-R0323 test file (beyond the two intentional corrections
above) are **not** modified by this Release.
