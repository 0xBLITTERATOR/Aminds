# R0298 — Source Contribution

R0298 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 1 opcode constant pair
  (`AM_CPU_OPCODE_CHK_W_MASK`/`MATCH`), inserted immediately after
  LEA's own block and before PEA's own block, with a doc comment
  covering the encoding derivation, the scoping rationale (Dy,Dx
  only), and the CCR resolution rationale (contrasted explicitly
  against R0293's own ABCD/SBCD/NBCD choice).
- `src/machine/am_cpu.c` — adds 1 new handler (`handle_chk_w`),
  placed immediately after `handle_trapv`; 1 new `k_opcode_table` row;
  entry-count doc comment bumped 1073 → 1074.
- `tests/machine/test_cpu_chk.c` — **NEW FILE**, 26 checks across 10
  test functions, following `test_cpu_trap.c`'s own style, including
  its own via-dispatch failure-testing technique.
- `CMakeLists.txt` — **one new executable** (`test_cpu_chk`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0298 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
