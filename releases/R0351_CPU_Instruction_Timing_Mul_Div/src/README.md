# R0351 — Source Contribution

- `src/machine/am_cpu.c`
  - 2 new static helpers, `mulu_source_count` (popcount of the source
    word) and `muls_source_count` (10/01 patterns in the 17-bit source),
    implementing the two documented definitions verbatim.
  - 21 new `am_cpu_timing_cell_t` constants for DIVU's ten memory forms
    and DIVS's eleven. DIVU's register cell is R0326's own
    `k_timing_divu_w_maximum`, reused rather than duplicated.
  - 22 new `am_cpu_movem_timing_t` formula constants for MULU/MULS.
    The type's name still says MOVEM because renaming it would touch
    R0347's 28 constants and 28 call sites — incidental refactoring
    inside a feature Release (Manifest Sec 6.5).
  - Four `*_w_finish` helpers take their form's cell as a parameter;
    `mulu_w_finish`/`muls_w_finish` additionally publish `EXACT` with
    the computed count, and `divs_w_finish` gains publication on both
    non-zero-divisor outcomes. 44 call sites updated.
  - 43 row-gate flips (`0u → 1u`) — **the last in the campaign**.
  - No public type, no header change, no new CPU state.
- `CMakeLists.txt` — one new executable (`test_cpu_timing_mul_div`).
- `tests/machine/test_cpu_timing_exposure.c` (3 sites) and
  `test_cpu_timing_access_count.c` (1 site) — the disclosed placeholder
  rewrites.

**Why the finish helpers changed shape.** `divu_w_finish` has published
since R0326 using the **register** cell, and R0326's own comment
predicted that its ten gated-0 memory siblings would need their own
composed cells when their batch landed. Flipping gates alone would have
published the register value for memory forms. Each helper now receives
its form's cell — the same structural fix R0349 applied to
`chk_check_bounds`, for the same reason: the shared core is the only
place that knows the outcome.

`include/aminds/am_cpu.h` is **not** modified — as it has not been at
any of the twenty-five data batches.
