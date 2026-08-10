# R0011 — Source Contribution

R0011 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds the
  `AM_CPU_OPCODE_SUB_L_DN_DN_MASK`/`MATCH` constants, one new private
  handler (`handle_sub_l_dn_dn`), and one new row in the existing
  opcode dispatch table. See `../specs/sub_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
SUB.L Dn,Dn touches no memory and introduces no new failure mode.

No memory-addressing form, no SUBA.L/SUBA.W, no SUBX, no CMP, and no
Raspberry Pi-specific code is introduced — see the Release Document,
Section 4 ("Excluded").
