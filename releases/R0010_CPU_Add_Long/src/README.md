# R0010 — Source Contribution

R0010 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_SR_X` (defined for the first time), the
  `AM_CPU_OPCODE_ADD_L_DN_DN_MASK`/`MATCH` constants, one new private
  handler (`handle_add_l_dn_dn`), and one new row in the existing
  opcode dispatch table. See `../specs/add_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
ADD.L Dn,Dn touches no memory and introduces no new failure mode.

No memory-addressing form, no ADDA.L/ADDA.W, no ADDX, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
