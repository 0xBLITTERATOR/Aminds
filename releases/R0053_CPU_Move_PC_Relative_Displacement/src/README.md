# R0053 — Source Contribution

R0053 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_PCDI_DN_MASK`/`MATCH` and one new private
  handler (`handle_move_l_pcdi_dn`, reusing `am_memory_read16`/
  `read32` (R0004/R0025) unchanged), and one new row in the existing
  opcode dispatch table. No new Memory primitive and no new address-
  register helper is introduced by this Release — this is the first
  addressing-mode handler to use `cpu->pc` itself as an arithmetic
  base, rather than calling `read_address_register`. See
  `../specs/move_pcdi_dn_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction (permanently out of scope, by real hardware
construction — see the Release Document, Section 4), no byte/word
waves, no PC-relative Indexed or Immediate addressing modes, no
JMP/JSR, and no Raspberry Pi-specific code is introduced.
