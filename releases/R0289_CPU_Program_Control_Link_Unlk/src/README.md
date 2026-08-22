# R0289 — Source Contribution

R0289 extends one existing module and adds one new test file — no new
ADR:

- `include/aminds/am_cpu.h` — adds 2 opcode constant pairs
  (`AM_CPU_OPCODE_LINK_MASK`/`MATCH`, `AM_CPU_OPCODE_UNLK_MASK`/
  `MATCH`) with a doc comment covering the encoding derivation, the
  full step-by-step semantics for both mnemonics, the `An == A7`
  self-referential special case in both directions, and the
  fallible-pop-before-mutation ordering UNLK specifically requires.
- `src/machine/am_cpu.c` — adds 2 new handlers (`handle_link`,
  `handle_unlk`), placed immediately before `handle_move_an_usp`; 2
  new `k_opcode_table` rows; entry-count doc comment bumped
  989 → 991. Two genuine implementation bugs (LINK's own missing
  unconditional A7 commit; UNLK's own overwrite-instead-of-build-on-
  top-of ordering) were caught and fixed via direct hand-tracing and
  a standalone debug harness before the corresponding test file was
  even written — both fixes and their own reasoning are recorded in
  the handlers' own doc comments.
- `tests/machine/test_cpu_link_unlk.c` — **NEW FILE**, 26 checks
  across 10 test functions, following `test_cpu_bsr_rts.c`'s own
  bundled-pair structure, including both `An == A7` special-case
  tests and a non-A7 round-trip test. The `LINK A7`/`UNLK A7`
  non-round-trip property is documented in a trailing comment rather
  than asserted as a test.
- `CMakeLists.txt` — **one new executable** (`test_cpu_link_unlk`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every other
pre-R0289 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
