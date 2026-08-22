# R0287 — Source Contribution

R0287 extends one existing module, adds one new test file, and
corrects one pre-existing test file — no new ADR:

- `include/aminds/am_cpu.h` — adds 3 opcode constant pairs
  (`AM_CPU_OPCODE_CMPM_{B,W,L}_MASK`/`MATCH`) with a doc comment
  covering the encoding derivation (cross-checked against two
  independent pre-existing regression canaries), the postincrement
  ordering and partial-failure reasoning, and the same-register
  correctness risk.
- `src/machine/am_cpu.c` — adds 3 new handlers (`handle_cmpm_b`,
  `handle_cmpm_w`, `handle_cmpm_l`), placed immediately after the
  CMPA family's own last handler; each reads Ay (source) first with
  its own postincrement committed on success, then Ax (destination)
  second the same way, then applies CMP's own exact N/Z/V/C formula;
  3 new `k_opcode_table` rows; entry-count doc comment bumped
  972 → 975.
- `tests/machine/test_cpu_cmpm.c` — **NEW FILE**, 15 tests.
- `tests/machine/test_cpu_eor.c` — **24 pre-existing sites corrected**,
  each updated from "asserts CMPM-shaped opcode rejected as
  unimplemented" to "asserts CMPM's own real effect, no Dn register
  touched."
- `CMakeLists.txt` — **one new executable** (`test_cpu_cmpm`) — added
  to `add_executable`, `target_link_libraries`, `add_test`, and the
  `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0287 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
