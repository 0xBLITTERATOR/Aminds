# R0016 — Source Contribution

R0016 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_AND_L_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_L_DN_DN_MASK`/`MATCH`, two new private handlers
  (`handle_and_l_dn_dn`, `handle_or_l_dn_dn`), and two new rows in the
  existing opcode dispatch table. See `../specs/logical_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `tests/machine/test_cpu_cmp.c` are
**not** modified by this Release — neither AND.L nor OR.L touches
memory or introduces a new failure mode, and the EOR/CMPM
documentation finding recorded in `../specs/logical_semantics.md` is
for a future Release's own Gate 0, not this Release's own scope.

No memory-addressing form, no EOR (deliberately deferred - see
`../specs/logical_semantics.md`), no ANDI/ORI/EORI, no MULU/MULS/DIVU/
DIVS, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
