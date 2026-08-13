# R0073 — Source Contribution

R0073 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_DN_IX_MASK`/`MATCH`, one new private handler
  (`handle_add_l_dn_ix`, a read-modify-write reusing
  `read_address_register` (for both the base and, when selected, the
  index register), `am_memory_read16`/`read32`/`write32`, and R0010's
  own CCR formula, all unchanged), and one new row in the existing
  opcode dispatch table (now one hundred and fifty-four entries). No
  new Memory primitive and no new address-register helper is
  introduced. See `../specs/add_dn_ix_semantics.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and `tests/machine/test_cpu_move.c` are
**not** modified by this Release.

With this Release, ADD's own Indexed matrix is fully complete at `.L`
size, both directions. No byte/word forms yet, no other addressing
mode for ADD yet, and no Raspberry Pi-specific code is introduced.
