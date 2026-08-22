# R0283 — Source Contribution

R0283 extends one existing module and adds one new test file — no new
ADR:

- `include/aminds/am_cpu.h` — adds 2 opcode constant pairs
  (`AM_CPU_OPCODE_MOVE_AN_USP_MASK`/`MATCH`,
  `AM_CPU_OPCODE_MOVE_USP_AN_MASK`/`MATCH`) with a doc comment
  covering the encoding derivation, the deliberate deferral of the
  other three MOVE-SR/CCR forms, the privilege-check integration, and
  the `usp`-vs-A7-alias distinction (including why `reg==7` on the An
  side needed no new logic).
- `src/machine/am_cpu.c` — adds 2 new handlers (`handle_move_an_usp`,
  `handle_move_usp_an`), placed immediately after `handle_eori_w_sr`
  (adjacent to the other privileged-instruction handlers, reusing
  `enforce_supervisor_or_raise_privilege_violation` and
  `read_address_register`/`write_address_register` verbatim); 2 new
  `k_opcode_table` rows; entry-count doc comment bumped 938 → 940.
- `tests/machine/test_cpu_move_usp.c` — **NEW FILE**, 22 checks
  across 9 test functions, following `test_cpu_trap.c`'s own style
  for a privileged, register-only mnemonic pair.
- `CMakeLists.txt` — **one new executable** (`test_cpu_move_usp`) —
  added to `add_executable`, `target_link_libraries`, `add_test`, and
  the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), and every pre-
R0283 test file are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release is the fifth to extend R0279's own exception-architecture
line of work, and the smallest slice of the five-form `MOVE to/from
SR/CCR/USP` family — the other four forms are deliberately deferred
to their own future Releases per Section 15 of the Release Document.
