# R0291 — Source Contribution

R0291 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 24 opcode constant pairs
  (`AM_CPU_OPCODE_NEGX_B_MASK`/`MATCH` through `AM_CPU_OPCODE_NEGX_L_
  AL_MASK`/`MATCH`), inserted immediately after NEG's own memory-form
  block and before EXT.W/EXT.L, with a doc comment covering the full
  encoding derivation (direct cross-check against CLR/NEG/NOT), the
  adjacency-hazard confirmation against `MOVE SR,<ea>`'s own `0x40C0`
  slot, and the CCR formula rationale (X consumed as a genuine input;
  Z is sticky).
- `src/machine/am_cpu.c` — adds one new file-local helper
  (`set_negx_nz_flags`, adjacent to `set_nz_flags`); adds 24 new
  handlers, placed immediately after NEG's own memory-form handlers
  and before SWAP; 24 new `k_opcode_table` rows; entry-count doc
  comment bumped 1015 → 1039.
- `tests/machine/test_cpu_negx.c` — **NEW FILE**, 65 checks across 25
  test functions, following `test_cpu_neg.c`'s own structure and
  economy, with dedicated sticky-Z and X-as-input coverage plus a
  two-instruction chain test.
- `CMakeLists.txt` — **one new executable** (`test_cpu_negx`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0291 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
