# R0081 — Source Contribution

R0081 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK`/`MATCH`, one new private handler
  (`handle_add_l_pcdi_dn`, reusing `am_memory_read16`/`read32` and
  R0010's own CCR formula, all unchanged — no `read_address_register`
  call at all, since the base is `cpu->pc` itself, not any entry in
  `cpu->d[]`/`cpu->a[]`), and one new row in the existing opcode
  dispatch table (now one hundred and seventy-one entries). No new
  Memory primitive is introduced. See
  `../specs/add_pcdi_dn_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own PC-Relative Displacement mechanism is
established at `.L` size, read direction — the ONLY direction this
mechanism will ever have, by real hardware construction. No Raspberry
Pi-specific code is introduced.
