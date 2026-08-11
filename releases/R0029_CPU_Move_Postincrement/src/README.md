# R0029 — Source Contribution

R0029 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_PI_DN_MASK`/`MATCH`, one new private shared
  helper (`write_address_register`, the write-side mirror of
  `read_address_register` (R0025), resolving A7 correctly on write-
  back via `am_cpu_set_a7` rather than an out-of-bounds `cpu->a[7]`
  index), one new private handler (`handle_move_l_pi_dn`), and one new
  row in the existing opcode dispatch table. See
  `../specs/move_pi_dn_semantics.md` and `../docs/README.md` for why
  this doesn't require a new ADR despite being the milestone's first
  Postincrement addressing instruction.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release -
`MOVE.L (An)+,Dn` reuses `am_memory_read32` exactly as it already
exists, no new Memory interface was needed.

No MOVE.B/W (An)+,Dn, no MOVE.L Dn,(An)+ (write direction), no
predecrement addressing, no displacement/indexed/absolute/PC-relative
addressing modes, no JMP/JSR, and no Raspberry Pi-specific code is
introduced — see the Release Document, Section 4 ("Excluded").
