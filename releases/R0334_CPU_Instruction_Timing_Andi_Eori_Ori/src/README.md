# R0334 — Source Contribution

- `src/machine/am_cpu.c` — 72 new `static const am_cpu_timing_cell_t`
  constants (9 standalone `op #,Dn` values for ANDI/EORI/ORI at B/W/L,
  63 `Table 8-5 op #,M base + Table 8-1 EA` compositions), 72 new
  `timing_publish_cell(...)` calls, 72 row-gate flips (`0u → 1u`) in
  `k_opcode_table`. The six `_b_ccr`/`_w_sr` rows for ANDI/EORI/ORI are
  deliberately left at `0u` (`UNAVAILABLE`) — Table 8-12's own job, not
  this Release's. No function signature changes; no new type.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_andi_eori_ori`)
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's `COMMAND`/`COMMENT` lists.

`include/aminds/am_cpu.h` is **not** modified. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced.
