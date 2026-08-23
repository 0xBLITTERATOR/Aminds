# R0336 — Source Contribution

- `src/machine/am_cpu.c` — 1 new `static const am_cpu_timing_cell_t`
  constant (`k_timing_moveq`, the standalone printed value `4(1/0)`),
  1 new `timing_publish_cell(...)` call, 1 row-gate flip (`0u → 1u`)
  in `k_opcode_table`. No function signature changes; no new type.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_moveq`)
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's `COMMAND`/`COMMENT` lists.

`include/aminds/am_cpu.h` is **not** modified. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced.
