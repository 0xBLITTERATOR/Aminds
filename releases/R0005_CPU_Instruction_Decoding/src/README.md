# R0005 — Source Contribution

R0005 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds CCR N/Z/V/C
  masks, `AM_CPU_OPCODE_MOVEQ_MASK`/`MATCH`, the private opcode
  dispatch table, `handle_nop` (refactor of R0004's inline logic),
  `handle_moveq` (new), and `set_nz_flags`. See
  `../specs/cpu_dispatch_table.md`, `../specs/moveq_semantics.md` and
  `../specs/condition_code_register.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release — MOVEQ
touches no memory and introduces no new failure mode.

No instruction other than NOP and MOVEQ, no memory-addressing
instruction, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
