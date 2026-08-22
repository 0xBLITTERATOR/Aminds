# R0303 — Source Contribution

R0303 extends two existing modules — no new ADR:

- `include/aminds/am_cpu.h` — adds 20 opcode constant pairs
  (`AM_CPU_OPCODE_MULU_W_AI_MASK`/`MATCH` through
  `AM_CPU_OPCODE_MULS_W_IMM_MASK`/`MATCH`), inserted immediately
  after R0302's own `Dy,Dx` block, with a doc comment covering the
  full derivation (substitution into the `Dy,Dx` base MATCH),
  real-hardware cross-check values, and the collision-hazard
  re-confirmation against EXG's own rows.
- `src/machine/am_cpu.c` — adds 2 new file-local shared helpers
  (`mulu_w_finish`, `muls_w_finish`), refactors `handle_mulu_w`/
  `handle_muls_w` to use them, adds 20 new handlers
  (`handle_mulu_w_ai` through `handle_muls_w_imm`); 20 new
  `k_opcode_table` rows; entry-count doc comment bumped 1091 → 1111.
- `tests/machine/test_cpu_mulu_muls.c` — **extended in place** (not
  forked), 67 new checks across 21 new test functions.
- `CMakeLists.txt` — **no new executable** (`test_cpu_mulu_muls`
  extended, not forked) — only the `verify` target's own
  `COMMENT`/echo wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0303 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
