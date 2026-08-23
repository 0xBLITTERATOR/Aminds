# R0343 — Source Contribution

- `src/machine/am_cpu.c`
  - 1 new macro, `AM_CPU_TIMING_SHIFT_REGISTER_BASE_LONG 8u`, extending
    R0326's own `AM_CPU_TIMING_SHIFT_REGISTER_*` family rather than
    restating it.
  - 7 new `static const am_cpu_timing_cell_t` cells
    (`k_timing_shift_mem_*`), shared across all eight mnemonics because
    Table 8-7 prints them as one row.
  - 1 new file-local static helper, `timing_publish_shift_register`,
    beside the existing `timing_publish_cell`.
  - 127 `timing_publish_*` call sites across 103 handlers — the 24
    register-count handlers take two each, one per `cpu->pc +=` path
    (their zero-effect early return is a real publication path).
  - 103 row-gate flips (`0u → 1u`).
  - No function signature changes; no new type; no new CPU state.
- `CMakeLists.txt` — one new executable
  (`test_cpu_timing_shift_rotate`) added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's
  `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_exposure.c` and
  `tests/machine/test_cpu_timing_access_count.c` — the disclosed
  placeholder-swap correction, plus `test_match_rows_b9` in the latter.

**Deliberately untouched:** `handle_lsl_w_dn`, R0326's own proof-set
form, keeps its original inline publication and is not routed through
the new helper (Manifest Sec 6.5).

`include/aminds/am_cpu.h` is **not** modified. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.

No Raspberry Pi-specific code is introduced. No new addressing-mode
decoding is introduced — the 104-handler shift/rotate dispatch surface
was already complete before this Release.
