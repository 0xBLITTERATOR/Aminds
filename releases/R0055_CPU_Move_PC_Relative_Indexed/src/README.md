# R0055 — Source Contribution

R0055 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_L_PCIX_DN_MASK`/`MATCH`, one new private handler
  (`handle_move_l_pcix_dn`, combining R0041's own brief-extension-word
  decode and three-term sum with R0053's own `cpu->pc + 2` base), and
  one new row in the existing opcode dispatch table. No new Memory
  primitive and no new helper function is introduced by this Release —
  `read_address_register` is reused unchanged for the INDEX role only
  (never for the base, which is `cpu->pc + 2`). See
  `../specs/move_pcix_dn_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction (permanently out of scope for this entire
mechanism, confirmed fresh via Musashi's own opcode table), no
immediate addressing, no JMP/JSR, and no Raspberry Pi-specific code is
introduced. With this Release, MOVE's own addressing-mode surface is
down to its FINAL remaining sub-form: immediate addressing (mode
111/100).
