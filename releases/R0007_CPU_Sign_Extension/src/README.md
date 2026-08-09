# R0007 — Source Contribution

R0007 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_EXT_W_MASK`/`MATCH`, `AM_CPU_OPCODE_EXT_L_MASK`/`MATCH`,
  two new private handlers (`handle_ext_w`, `handle_ext_l`), and two
  new rows in the existing opcode dispatch table. See
  `../specs/ext_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
neither EXT.W nor EXT.L touches memory or introduces a new failure
mode.

No EXTB.L, no memory-addressing form, and no Raspberry Pi-specific
code is introduced — see the Release Document, Section 4 ("Excluded").
