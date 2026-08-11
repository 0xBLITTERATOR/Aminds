# R0038 — Source Contribution

R0038 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_DN_DI_MASK`/`MATCH` and one new private handler
  (`handle_move_l_dn_di`, reusing `read_address_register` (R0025) and
  `am_memory_read16`/`write32` (R0004/R0004) unchanged), and one new
  row in the existing opcode dispatch table. No new Memory primitive
  and no new address-register helper is introduced by this Release.
  See `../specs/move_dn_di_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No byte/word second wave, no Indexed/absolute/PC-relative/immediate
addressing modes, no JMP/JSR, and no Raspberry Pi-specific code is
introduced — see the Release Document, Section 4 ("Excluded").
