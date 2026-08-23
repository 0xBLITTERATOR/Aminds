# R0341 — Source Contribution

- `src/machine/am_cpu.c` — 2 new `static const am_cpu_timing_cell_t`
  constants (`k_timing_scc_dn_false` = `4(1/0)`, `k_timing_scc_dn_true`
  = `6(1/0)`), 1 new `timing_publish_cell(...)` call inside the shared
  `resolve_scc` function (selecting dynamically between the two
  constants based on the real evaluated `condition_true`, covering all
  16 conditions through the one shared call site), 16 row-gate flips
  (`0u → 1u`) in `k_opcode_table` (one per condition's own dispatch
  entry). No function signature changes; no new type.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_scc`) added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's `COMMAND`/`COMMENT` lists.

`include/aminds/am_cpu.h` is **not** modified. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced. No new addressing-mode
decoding is introduced for Scc (its own memory-form dispatch rows
remain absent — see this Release's own docs/README.md).
