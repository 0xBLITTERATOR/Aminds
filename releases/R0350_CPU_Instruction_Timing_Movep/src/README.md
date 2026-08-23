# R0350 — Source Contribution

- `src/machine/am_cpu.c` — 4 new `static const am_cpu_timing_cell_t`
  constants (`k_timing_movep_{w,l}_{re,er}`); 4 new
  `timing_publish_cell(...)` calls after each handler's single
  `cpu->pc +=`; 4 row-gate flips. No signature changes, no new type, no
  new CPU state, no new helper.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_movep`) wired
  into `add_executable`, `target_link_libraries`, `add_test` and the
  `verify` target.
- `tests/machine/test_cpu_timing_access_count.c` — one new function.

`include/aminds/am_cpu.h` is **not** modified, and neither is
`tests/machine/test_cpu_timing_exposure.c`. All other machine headers
and sources, `src/hal/**` and `src/bootstrap/**` are unmodified.
