# R0056 — Source Contribution

R0056 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_MOVE_B_PCIX_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_MOVE_W_PCIX_DN_MASK`/`MATCH`, two new private
  handlers (`handle_move_b_pcix_dn`, `handle_move_w_pcix_dn`, reusing
  `am_memory_read8`/`read16` (R0004/R0027) and R0055's own extension-
  word-decode/three-term-sum computation unchanged), and two new rows
  in the existing opcode dispatch table. No new Memory primitive and
  no new helper function is introduced by this Release. See
  `../specs/move_pcix_dn_semantics_bw.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h`/
`src/machine/am_memory.c` are **not** modified by this Release.

No write direction (permanently out of scope for this entire
mechanism, re-confirmed fresh at these sizes), no immediate
addressing, no JMP/JSR, and no Raspberry Pi-specific code is
introduced. With this Release, PC-relative Indexed addressing's own
entire addressing-mode coverage is complete, and MOVE's own
addressing-mode surface is down to its FINAL sub-form: immediate
addressing (mode 111/100).
