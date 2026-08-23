# R0340 — Source Contribution

- `src/machine/am_cpu.c` — 8 new `static const am_cpu_timing_cell_t`
  constants (1 standalone `Register` value, 7 `Table 8-6 Memory base +
  Table 8-1 EA` compositions — each memory-form constant's own comment
  cites X-P7/S-2 and this Release's own specs directly), 8 new
  `timing_publish_cell(...)` calls, 8 row-gate flips (`0u → 1u`) in
  `k_opcode_table`. No function signature changes; no new type.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_tas`) added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_access_count.c` — one new helper,
  `expect_tas_lock_difference` (S-2-accurate wording, distinct from
  the existing S-1-specific `expect_recorded_difference`).

`include/aminds/am_cpu.h` is **not** modified.
`releases/R0326_CPU_Instruction_Timing_Exposure/specs/instruction_timing_semantics.md`
is **not** modified (frozen, Manifest Sec 11.2) — this Release's own
new S-2/X-P7 registration lives in this batch's own documents and in
`MACHINE_TIMING_MILESTONE_STATE.md`.
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_timing.h`, `src/machine/am_timing.c`,
`include/aminds/am_machine.h`, `src/machine/am_machine.c`,
`include/aminds/am_status.h`, `src/hal/**`, and `src/bootstrap/**` are
all unmodified.

No Raspberry Pi-specific code is introduced.
