# R0279 — Source Contribution

R0279 extends one existing module, adds one new test file, and
introduces one new ADR:

- `include/aminds/am_cpu.h` — adds the `am_cpu_raise_exception`
  public function declaration (inserted after `am_cpu_reset`'s own
  declaration, with an extensive doc comment covering the
  vector-read extension of `am_cpu_reset`'s own precedent, the
  explicit-ssp-targeting rationale, the real PC-then-SR push order,
  partial-failure documentation, and the explicit non-goal of NOT
  being wired to a general "unmatched opcode" catch-all), plus 2
  new opcode constant pairs (`AM_CPU_OPCODE_ILLEGAL_MASK`/`MATCH`,
  `AM_CPU_OPCODE_RTE_MASK`/`MATCH`) with a doc comment covering the
  `0x4AFC`-as-ISA-reserved-illegal derivation and RTE's own
  frame-reversal logic and non-enforcement-of-privilege limitation.
- `src/machine/am_cpu.c` — adds `am_cpu_raise_exception` (implemented
  immediately after `am_cpu_reset`'s own closing brace), and two new
  private handlers (`handle_illegal`, `handle_rte`, implemented
  immediately after `handle_rts`'s own closing brace); 2 new
  `k_opcode_table` rows.
- `tests/machine/test_cpu_exception.c` — **NEW FILE**, 18 tests,
  following `test_cpu_reset.c`'s own style for the direct-primitive
  tests and `test_cpu_bsr_rts.c`'s own bundling-two-mnemonics-in-one-
  file style for the `ILLEGAL`/`RTE` opcode-level tests.
- `docs/adr/0009-cpu-exception-entry-primitive.md` — **NEW ADR**, the
  first since ADR-0008 (R0123).
- `CMakeLists.txt` — **one new executable** (`test_cpu_exception`,
  unlike every R0269-R0278 Release which extended an existing file)
  — added to `add_executable`, `target_link_libraries`, `add_test`,
  and the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0279 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release introduces the project's first real MC68000 exception
mechanism, ending a ten-Release gap (R0269-R0278) explicitly flagged
in `CPU_MILESTONE_STATE.md` as the milestone's own single
highest-significance remaining gap.
