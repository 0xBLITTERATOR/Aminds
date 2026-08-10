# R0017 — Source Contribution

R0017 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_EOR_L_DN_DN_MASK`/`MATCH`, one new private handler
  (`handle_eor_l_dn_dn`, with `reg_src`/`reg_dst` deliberately named
  and commented to make the register-role reversal unmissable), and
  one new row in the existing opcode dispatch table. See
  `../specs/logical_eor_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `tests/machine/test_cpu_cmp.c` are
**not** modified by this Release — EOR.L Dn,Dn touches no memory and
introduces no new failure mode, and (confirmed, not assumed) this
Release's opcode does not overlap `test_cpu_cmp.c`'s own `0xB100`
regression, which belongs to a future EOR.B Release instead.

No memory-addressing form, no EOR.B/W (deliberately deferred - see
`../specs/logical_eor_semantics.md`), no ANDI/ORI/EORI, no CMPM, and
no Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
