# R0345 — Source Contribution

- `src/machine/am_cpu.c` — 5 new `static const am_cpu_timing_cell_t`
  constants (`k_timing_bra`, `k_timing_bsr`, `k_timing_dbcc_cc_true`,
  `k_timing_dbcc_branch_taken`, `k_timing_dbcc_expired`); 5 new
  `timing_publish_cell(...)` call sites — one each in `handle_bra` and
  `handle_bsr`, three in the shared `resolve_dbcc` (one per outcome
  cell, covering all sixteen DBcc conditions through one function); 18
  row-gate flips (`0u → 1u`). No function signature changes; no new
  type; no new CPU state; no new helper.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_conditional`)
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_access_count.c` — two new functions.
- `tests/machine/test_cpu_timing_exposure.c` — the disclosed
  correction (Release Document Section 3).

**Publication placement note.** `handle_bsr`'s publish call sits after
`cpu->pc = branch_target`, on the success path only. It is deliberately
NOT on the Address-Error trapped path: a trapped execution's cost is
the exception entry's, published centrally by
`am_cpu_raise_address_error` (X-C2/X-P5), and publishing here would
overwrite it with the instruction's own figure.

`include/aminds/am_cpu.h` is **not** modified.
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_timing.h`, `src/machine/am_timing.c`,
`include/aminds/am_machine.h`, `src/machine/am_machine.c`,
`include/aminds/am_status.h`, `src/hal/**`, and `src/bootstrap/**` are
all unmodified.

No Raspberry Pi-specific code is introduced.
