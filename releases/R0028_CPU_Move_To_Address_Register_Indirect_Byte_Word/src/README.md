# R0028 — Source Contribution

R0028 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_DN_AI_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_DN_AI_MASK`/`MATCH`, two new private handlers
  (`handle_move_b_dn_ai`, `handle_move_w_dn_ai`, both reusing
  `read_address_register` (R0025) unchanged and `am_memory_write8`
  (R0027)/`am_memory_write16` (R0004) unchanged - no new Memory
  primitive), and two new rows in the existing opcode dispatch table.
  See `../specs/move_dn_ai_semantics_bw.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release - the
first MOVE address-register-indirect Release to leave `am_memory.*`
completely untouched.

No MOVE.L/B/W (An),(An) (memory-to-memory), no MOVE.L/B/W Dn,An /
An,Dn-reversed forms, no postincrement/predecrement/displacement/
indexed/absolute/PC-relative addressing modes, no JMP/JSR, and no
Raspberry Pi-specific code is introduced — see the Release Document,
Section 4 ("Excluded").
