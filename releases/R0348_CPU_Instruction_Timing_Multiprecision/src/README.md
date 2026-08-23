# R0348 — Source Contribution

- `src/machine/am_cpu.c` — 19 new `static const am_cpu_timing_cell_t`
  constants (`k_timing_{addx,subx}_{b,w,l}[_pd]`,
  `k_timing_cmpm_{b,w,l}`, `k_timing_{abcd,sbcd}[_pd]`); 19 new
  `timing_publish_cell(...)` calls; 19 row-gate flips (`0u → 1u`). No
  function signature changes; no new type; no new CPU state; no new
  helper.
- `CMakeLists.txt` — one new executable
  (`test_cpu_timing_multiprecision`) added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's
  `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_access_count.c` — one new function
  plus one placeholder-swap call site.
- `tests/machine/test_cpu_timing_exposure.c` — three placeholder-swap
  call sites.

**Publication placement note.** Every call sits after the handler's
single `cpu->pc +=`, reached only once the transfer has succeeded; a
predecrement operand that faults on an odd address returns earlier and
is deliberately left unpublished, because a trapped execution's cost is
the exception entry's, published centrally (X-C2/X-P5).

`include/aminds/am_cpu.h` is **not** modified.
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_timing.h`, `src/machine/am_timing.c`,
`include/aminds/am_machine.h`, `src/machine/am_machine.c`,
`include/aminds/am_status.h`, `src/hal/**`, and `src/bootstrap/**` are
all unmodified.

No Raspberry Pi-specific code is introduced. `handle_mulu_w_ai` — the
new placeholder — is untouched and remains gated `0`.
