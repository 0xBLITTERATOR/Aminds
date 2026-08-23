# R0349 — Source Contribution

- `src/machine/am_cpu.c`
  - 64 new `static const am_cpu_timing_cell_t` constants — 63 published
    `EXACT`, 1 (`k_timing_rtr`) published `CONVENTION` as **X-C5**.
  - 64 `timing_publish_cell(...)` calls.
  - `chk_check_bounds` gains one parameter, `const am_cpu_timing_cell_t
    *no_trap_cell`, and publishes on its **in-bounds branch only**. The
    eleven CHK handlers pass their own cell. This is a file-local static
    helper; the change was made because the helper is the only place
    that knows the bounds outcome, and because publishing in the callers
    broke a frozen invariant (see below).
  - `handle_trapv` publishes in its **V-clear branch**, not on the trap
    path.
  - 65 row-gate flips (`0u → 1u`) — the 64 above plus **ILLEGAL**, whose
    cost is Table 8-14's Illegal Instruction entry published centrally,
    so it needs a gate and no constant of its own.
  - No public type, no header change, no new CPU state.
- `CMakeLists.txt` — one new executable
  (`test_cpu_timing_miscellaneous`) wired into `add_executable`,
  `target_link_libraries`, `add_test` and the `verify` target.
- `tests/machine/test_cpu_timing_access_count.c` — three new functions
  and one new helper.

**Why `chk_check_bounds` changed shape.** Publishing in the eleven
callers, before their tail call, was tried first. A frozen R0326-era
test asserts that CHK leaves `am_cpu_t` byte-for-byte unchanged on the
**failure** path, and `last_instruction_timing` is part of that struct;
the early publish broke it. Moving the publication inside the helper
puts it on the only branch where it is correct — in bounds — and leaves
the trap path to the central publisher and the failure path untouched.

**A recorded CPU-implementation gap, not repaired here (S-4).**
`handle_move_sr_dest_*` write their memory destination without the
documented read-modify-write read, while `handle_clr_*` deliberately
perform it. Both document the same `8(1/1)` shape. Making them
consistent is CPU-architecture work, outside a timing-data batch
(Manifest Sec 6.5); it is entered in the milestone state file's gaps
registry.

`include/aminds/am_cpu.h` is **not** modified, and neither is
`tests/machine/test_cpu_timing_exposure.c`. `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`,
`src/hal/**`, and `src/bootstrap/**` are all unmodified.
