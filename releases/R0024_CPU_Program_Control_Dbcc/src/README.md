# R0024 — Source Contribution

R0024 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds sixteen
  `AM_CPU_OPCODE_DB<cc>_MASK`/`MATCH` constant pairs (reusing R0023's
  own corrected `0xFFF8` mask shape directly), one new private shared
  helper (`resolve_dbcc`, the test/decrement/branch computation all
  sixteen conditions share), sixteen new private handlers
  (`handle_dbt` through `handle_dble`, each supplying only its own
  one-line condition test), and sixteen new rows in the existing
  opcode dispatch table. See `../specs/dbcc_semantics.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release - DBcc
reuses `am_memory_read16` exactly as R0020/R0021 already established.

No full-EA forms, no JMP/JSR (a different mechanism), no RTE/RTD, no
memory-addressing-mode form of anything, and no Raspberry Pi-specific
code is introduced — see the Release Document, Section 4 ("Excluded").
