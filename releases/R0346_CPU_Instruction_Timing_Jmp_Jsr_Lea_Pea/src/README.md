# R0346 — Source Contribution

- `src/machine/am_cpu.c` — 28 new `static const am_cpu_timing_cell_t`
  constants (`k_timing_{jmp,jsr,lea,pea}_{ai,di,ix,aw,al,pcdi,pcix}`);
  28 new `timing_publish_cell(...)` calls; 28 row-gate flips
  (`0u → 1u`). No function signature changes; no new type; no new CPU
  state; no new helper.
- `CMakeLists.txt` — one new executable
  (`test_cpu_timing_jmp_jsr_lea_pea`) added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's
  `COMMAND`/`COMMENT` lists.
- `tests/machine/test_cpu_timing_access_count.c` — two new functions.

**Publication placement note.** Every call sits before its handler's
last `return AM_OK`, which is the success path. JSR and PEA push a
32-bit value and can end in an Address Error; their trapped paths
return earlier and are deliberately left unpublished, because a trapped
execution's cost is the exception entry's, published centrally by
`am_cpu_raise_address_error` (X-C2/X-P5). Publishing there would
overwrite the entry's figure with the instruction's own. Same rule
R0345 applied to BSR.

`include/aminds/am_cpu.h` is **not** modified, and neither is
`tests/machine/test_cpu_timing_exposure.c`.
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_timing.h`, `src/machine/am_timing.c`,
`include/aminds/am_machine.h`, `src/machine/am_machine.c`,
`include/aminds/am_status.h`, `src/hal/**`, and `src/bootstrap/**` are
all unmodified.

No Raspberry Pi-specific code is introduced. MOVEM's 28 handlers are
untouched and remain gated `0`.
