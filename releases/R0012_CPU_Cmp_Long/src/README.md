# R0012 — Source Contribution

R0012 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds the
  `AM_CPU_OPCODE_CMP_L_DN_DN_MASK`/`MATCH` constants, one new private
  handler (`handle_cmp_l_dn_dn`), and one new row in the existing
  opcode dispatch table. See `../specs/cmp_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
CMP.L Dn,Dn touches no memory and introduces no new failure mode.

No memory-addressing form, no CMPA.L/CMPA.W, no CMPM, no CMPI, and no
Raspberry Pi-specific code is introduced — see the Release Document,
Section 4 ("Excluded").
