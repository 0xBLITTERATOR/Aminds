# R0021 — Source Contribution

R0021 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds fourteen
  `AM_CPU_OPCODE_B??_MASK`/`MATCH` constant pairs, one new private
  shared helper (`resolve_conditional_branch`, the branch/no-branch pc
  computation all fourteen conditions share), fourteen new private
  handlers (`handle_bhi` through `handle_ble`, each supplying only its
  own one-line condition test), and fourteen new rows in the existing
  opcode dispatch table. See `../specs/bcc_semantics.md` and
  `../docs/README.md` for why `handle_bra` (R0020) is deliberately
  left untouched rather than refactored to share the new helper.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release - Bcc
reuses `am_memory_read16` exactly as R0020 already established, no
new Memory interface was needed.

No BSR (deliberately deferred - needs its own new mechanism), no
DBcc/Scc/JMP/JSR/RTS/RTE, no memory-addressing-mode form of anything,
and no Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
