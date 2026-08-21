# R0242 — Source Contribution

R0242 extends one existing module and adds one new test executable at
the repository root:

- `include/aminds/am_cpu.h` — adds seven
  `AM_CPU_OPCODE_PEA_{AI,DI,IX,AW,AL,PCDI,PCIX}_MASK`/`MATCH` constant
  pairs and one consolidated doc comment (`MASK = 0xFFF8` for AI/DI/IX,
  `0xFFFF` for AW/AL/PCDI/PCIX).
- `src/machine/am_cpu.c` — adds seven new private handlers
  (`handle_pea_ai` through `handle_pea_pcix`), each reusing its own
  corresponding `handle_lea_*`'s own R0241 address-computation formula
  combined with `handle_bsr`'s own R0022 push discipline
  (`am_cpu_get_a7`/`am_cpu_set_a7`); seven new `k_opcode_table` rows;
  entry-count comment updated to "four hundred and fifty-one entries".
- `tests/machine/test_cpu_pea.c` — **new file**.
- `CMakeLists.txt` — new `test_cpu_pea` executable target, new
  `add_test`, new `verify` target wiring.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
