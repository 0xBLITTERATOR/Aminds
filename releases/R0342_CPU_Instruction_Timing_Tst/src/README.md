# R0342 — Source Contribution

- `src/machine/am_cpu.c` — 24 new `static const am_cpu_timing_cell_t`
  constants (3 register-form, all `4(1/0)`; 21 memory-form, composed
  with Table 8-1), 24 new `timing_publish_cell(...)` calls (one per
  handler, inserted immediately after each handler's own
  `cpu->pc +=` line), 24 row-gate flips (`0u → 1u`) in
  `k_opcode_table`. No function signature changes; no new type.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_tst`) added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_exposure.c` — the disclosed
  placeholder-swap correction (3 call sites, `TST.W` → `ASL.W (An)`),
  not new coverage.
- `tests/machine/test_cpu_timing_access_count.c` — one new function
  (`test_match_rows_b8e`, all 24 forms exhaustively) plus the
  disclosed placeholder-swap correction (1 call site).

`include/aminds/am_cpu.h` is **not** modified. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced. No new addressing-mode
decoding is introduced — TST's own 24-form dispatch surface was
already complete before this Release.
