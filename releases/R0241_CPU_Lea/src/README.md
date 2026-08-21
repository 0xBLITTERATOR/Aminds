# R0241 — Source Contribution

R0241 extends one existing module and adds one new test executable at
the repository root:

- `include/aminds/am_cpu.h` — adds seven
  `AM_CPU_OPCODE_LEA_{AI,DI,IX,AW,AL,PCDI,PCIX}_MASK`/`MATCH` constant
  pairs and one consolidated doc comment (`MASK = 0xF1F8` for AI/DI/IX,
  `0xF1FF` for AW/AL/PCDI/PCIX).
- `src/machine/am_cpu.c` — adds seven new private handlers
  (`handle_lea_ai` through `handle_lea_pcix`), each reusing an
  already-proven per-submode address-computation formula and storing
  the result directly into the destination address register via
  `write_address_register`; seven new `k_opcode_table` rows;
  entry-count comment updated to "four hundred and forty-four
  entries".
- `tests/machine/test_cpu_lea.c` — **new file**.
- `CMakeLists.txt` — new `test_cpu_lea` executable target, new
  `add_test`, new `verify` target wiring.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
