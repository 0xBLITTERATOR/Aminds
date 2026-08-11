# R0022 — Source Contribution

R0022 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds the public
  `am_cpu_get_a7`/`am_cpu_set_a7` accessors (deferred since R0004),
  `AM_CPU_OPCODE_BSR_MASK`/`MATCH` and `AM_CPU_OPCODE_RTS_MASK`/`MATCH`,
  two new private handlers (`handle_bsr`, the project's first
  handler-initiated Memory write, and `handle_rts`), and two new rows
  in the existing opcode dispatch table. See
  `../specs/bsr_rts_semantics.md` and `../docs/README.md` for why
  neither the write path nor the new public accessors require a new
  ADR.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release - BSR
reuses `am_memory_write32` exactly as its own R0003 doc comment
already anticipated, no new Memory interface was needed.

No DBcc/Scc, no JMP/JSR (full effective-address modes - a different
mechanism), no RTE/RTD, no memory-addressing-mode form of anything,
and no Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
