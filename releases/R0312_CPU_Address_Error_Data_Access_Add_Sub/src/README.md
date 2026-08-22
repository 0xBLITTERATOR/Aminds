# R0312 — Source Contribution

R0312 extends one existing module only:

- `src/machine/am_cpu.c` — 64 existing handlers (`handle_add_*` and
  `handle_sub_*` memory-form functions) converted to call R0311's own
  `data_read16`/`data_read32`/`data_write16`/`data_write32` wrappers
  instead of `am_memory_read16`/`read32`/`write16`/`write32` directly,
  via a scripted mechanical transform. No new functions are added -
  the wrapper functions and `am_cpu_raise_address_error` are reused
  verbatim from R0311/R0310.
- `tests/machine/test_cpu_address_error_add_sub.c` — **NEW FILE**, 21
  checks across 7 test functions.
- `CMakeLists.txt` — **one new executable**
  (`test_cpu_address_error_add_sub`) — added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's own
  `COMMAND`/`DEPENDS`/`COMMENT` lists.

`include/aminds/am_cpu.h` is **not** modified — no new declarations
are needed.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0312 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
