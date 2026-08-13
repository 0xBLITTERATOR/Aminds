# R0059 — Source Contribution

R0059 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_ADD_L_AI_DN_MASK`/`MATCH`, one new private handler
  (`handle_add_l_ai_dn`, reusing `read_address_register` (R0025) and
  `am_memory_read32` (R0004) unchanged for the source operand, and
  R0010's own ADD.L Dn,Dn CCR formula unchanged), and one new row in
  the existing opcode dispatch table. No new Memory primitive, no new
  address-register helper, and no new CCR-computation logic is
  introduced by this Release — every piece is reused verbatim from an
  already-proven origin. See `../specs/add_ai_dn_semantics.md` and
  `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/
`src/machine/am_memory.c`, and — notably, for the first time since
R0008 — `tests/machine/test_cpu_move.c` are **not** modified by this
Release.

No write direction yet (`ADD.L Dn,(An)`, deferred to R0060), no byte/
word forms yet, and no Raspberry Pi-specific code is introduced. This
Release opens the CPU Architecture milestone's next phase: non-MOVE
instruction family `<ea>` support.
