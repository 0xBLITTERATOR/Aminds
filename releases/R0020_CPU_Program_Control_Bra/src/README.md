# R0020 — Source Contribution

R0020 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_BRA_MASK`/`MATCH`, one new private handler
  (`handle_bra`, the first handler to itself call `am_memory_read16`
  and the first whose new `cpu->pc` is a computed branch target rather
  than a fixed increment), and one new row in the existing opcode
  dispatch table. Also corrects `am_cpu_execute_instruction`'s own doc
  comment, which previously said Memory's accessor has "still exactly
  one caller" - now imprecise now that `handle_bra` is a second call
  site; corrected to state the actual invariant (one caller
  *subsystem*, not one caller *call site*). See
  `../specs/bra_semantics.md` and `../docs/README.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release - BRA
reuses `am_memory_read16` exactly as it already exists, no new Memory
interface was needed.

No BSR, no conditional Bcc variants (both deliberately deferred - see
`../specs/bra_semantics.md`), no DBcc/Scc/JMP/JSR/RTS/RTE, no
memory-addressing-mode form of anything, and no Raspberry Pi-specific
code is introduced — see the Release Document, Section 4 ("Excluded").
