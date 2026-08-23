# R0338 — Source Contribution

- `src/machine/am_cpu.c` — 96 new `static const am_cpu_timing_cell_t`
  constants (12 standalone `Register` values for CLR/NEG/NEGX/NOT at
  B/W/L, 84 `Table 8-6 Memory base + Table 8-1 EA` compositions), 96
  new `timing_publish_cell(...)` calls, 96 row-gate flips (`0u → 1u`)
  in `k_opcode_table`. No function signature changes; no new type.
- `CMakeLists.txt` — one new executable
  (`test_cpu_timing_clr_neg_negx_not`) added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's
  `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_exposure.c` — **disclosed correction**:
  `CLR.W`→`TST.W` in `test_an_unattached_form_reports_unavailable`,
  `test_an_unattached_trapped_form_reports_unavailable`, and
  `test_publication_is_deterministic`'s own mixed sequence. No
  assertion logic changed, only which opcode is exercised.

`include/aminds/am_cpu.h` is **not** modified. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced.
