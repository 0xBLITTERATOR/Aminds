# R0327 — Source Contribution

- `src/machine/am_cpu.c` — 76 new `static const am_cpu_timing_cell_t`
  constants (each citing its Table 8-2/8-3 row and column in a
  comment), 76 new `timing_publish_cell(...)` calls (one per handler,
  placed immediately before that handler's own `return AM_OK;`), and
  76 row-gate flips (`0u → 1u`) in `k_opcode_table`. No function
  signature changes; no new type; the four ADR-0011 data wrappers and
  every other handler are untouched.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_move`) added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's `COMMAND`/`COMMENT` lists.

`include/aminds/am_cpu.h` is **not** modified — this batch adds no
field, no type, no declaration. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced.
