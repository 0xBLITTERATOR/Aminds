# R0290 — Source Contribution

R0290 extends two existing modules and adds one new test file — no
new ADR:

- `include/aminds/am_cpu.h` — adds 24 opcode constant pairs
  (`AM_CPU_OPCODE_NEG_B_MASK`/`MATCH` through `AM_CPU_OPCODE_NEG_L_AL_
  MASK`/`MATCH`), inserted immediately after the CLR/NOT memory-form
  block and before EXT.W/EXT.L, with a doc comment covering the full
  encoding derivation (direct cross-check against CLR/NOT), the
  adjacency-hazard confirmation against `MOVE <ea>,CCR`'s own
  `0x44C0` slot, and the CCR formula rationale (SUB's own borrow/
  overflow formula reused with the minuend fixed at 0; X mirrors C).
- `src/machine/am_cpu.c` — adds 24 new handlers (`handle_neg_b`/`_w`/
  `_l` for Dn, plus `_ai`/`_pi`/`_pd`/`_di`/`_ix`/`_aw`/`_al` at each
  size), placed immediately after NOT's own memory-form handlers and
  before SWAP; 24 new `k_opcode_table` rows; entry-count doc comment
  bumped 991 → 1015.
- `tests/machine/test_cpu_neg.c` — **NEW FILE**, 60 checks across 24
  test functions, following `test_cpu_not.c`'s own structure and
  economy (full addressing-mode depth for `.L`, basic + misdecode
  coverage for `.B`/`.W` memory forms).
- `CMakeLists.txt` — **one new executable** (`test_cpu_neg`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0290 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
