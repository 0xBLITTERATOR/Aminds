# R0332 — Source Contribution

- `src/machine/am_cpu.c` — 57 new `static const am_cpu_timing_cell_t`
  constants (33 CMP `op<ea>,Dn base + Table 8-1 EA` compositions at
  B/W/L, 24 CMPA `op<ea>,An base + Table 8-1 EA` compositions at W/L),
  57 new `timing_publish_cell(...)` calls, 57 row-gate flips
  (`0u → 1u`) in `k_opcode_table`. No function signature changes; no
  new type.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_cmp`) added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's `COMMAND`/`COMMENT` lists.

`include/aminds/am_cpu.h` is **not** modified. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced.
