# R0347 — Source Contribution

- `src/machine/am_cpu.c`
  - 1 new file-local struct type, `am_cpu_movem_timing_t`, carrying six
    coefficients (`n_base`/`n_per`, `r_base`/`r_per`, `w_base`/`w_per`).
    Needed because MOVEM is the first form whose `n`, `r` **and** `w`
    all scale with the register count — `am_cpu_timing_cell_t` holds
    three fixed values and cannot express it.
  - 2 new static helpers: `movem_register_count` (popcount of the mask
    word, iterated exactly as the transfer helpers iterate it) and
    `timing_publish_movem` (computes the whole tuple; takes `kind` as a
    parameter because two forms publish `CONVENTION`).
  - 28 new formula constants — 26 published `EXACT`, **2 published
    `CONVENTION`** (`k_timing_movem_l_er_pi` = X-C3,
    `k_timing_movem_w_er_pcdi` = X-C4).
  - 28 `timing_publish_movem(...)` calls, each immediately after the
    handler's single `cpu->pc +=`.
  - 28 row-gate flips (`0u → 1u`).
  - No public type, no header change, no new CPU state.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_movem`) added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_access_count.c` — two new functions
  plus the new `expect_movem_extra_read_difference` helper.

**Publication placement note.** Every call sits after the handler's
single `cpu->pc +=`, which is reached only once the transfer has
succeeded; an Address-Error trap returns earlier and is deliberately
left unpublished, because a trapped execution's cost is the exception
entry's, published centrally (X-C2/X-P5).

`include/aminds/am_cpu.h` is **not** modified, and neither is
`tests/machine/test_cpu_timing_exposure.c`.
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_timing.h`, `src/machine/am_timing.c`,
`include/aminds/am_machine.h`, `src/machine/am_machine.c`,
`include/aminds/am_status.h`, `src/hal/**`, and `src/bootstrap/**` are
all unmodified.

No Raspberry Pi-specific code is introduced.
