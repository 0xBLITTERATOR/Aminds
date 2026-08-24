# R0365 — Source Changes

- `src/machine/am_cpu.c` — the only source file touched:
  `g_dispatch_index[65536]` and its guard, `dispatch_index_build()`
  next to `k_opcode_table`, a forward declaration above `am_cpu_init`
  so it can call the builder without being relocated across 53,000
  lines (§6.5), the dispatcher's scan replaced by the lookup, and the
  table's own header comment corrected so it no longer states the
  linear-scan decision as current.
- `tests/machine/test_cpu_dispatch_index.c`, `tests/bench/`,
  `CMakeLists.txt` — see tests/README.md.

**`k_opcode_table` is byte-identical** (137,308 bytes, verified against
`HEAD` programmatically). Zero-diff: `include/aminds/**`,
`am_memory.*`, `am_bus.*`, `am_timing.*`, `am_chipset.*`,
`am_machine.*`, `src/hal/**`, `src/bootstrap/**`, `tests/execution/**`,
every other suite and release folder.
