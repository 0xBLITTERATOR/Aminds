# R0299 — Source Contribution

R0299 extends two existing modules and extends one existing test file
— no new ADR:

- `include/aminds/am_cpu.h` — adds 10 opcode constant pairs
  (`AM_CPU_OPCODE_CHK_W_AI_MASK`/`MATCH` through `AM_CPU_OPCODE_CHK_W_
  IMM_MASK`/`MATCH`), inserted immediately after CHK.W Dy,Dx's own
  block and before PEA's own block, with a doc comment covering the
  encoding derivation and the shared-helper refactor rationale.
- `src/machine/am_cpu.c` — adds a new file-local shared helper
  (`chk_check_bounds`); refactors `handle_chk_w` to call it (behavior-
  preserving, confirmed via R0298's own unchanged test suite); adds 10
  new handlers; 10 new `k_opcode_table` rows; entry-count doc comment
  bumped 1074 → 1084.
- `tests/machine/test_cpu_chk.c` — **EXTENDED, not forked**: 35 new
  checks (61 total), following the "full depth for one representative
  form, economy for the rest" pattern this codebase's own large
  memory-form batches already established.

`CMakeLists.txt` is unchanged — no new executable this Release.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0299 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
