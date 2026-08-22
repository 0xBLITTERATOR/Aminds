# R0282 — Source Contribution

R0282 extends one existing module and three pre-existing test files —
no new files, no new executables, no new ADR:

- `include/aminds/am_cpu.h` — adds 3 opcode constant pairs
  (`AM_CPU_OPCODE_{ORI,ANDI,EORI}_W_SR_MASK`/`MATCH`) with a doc
  comment covering the single-bit encoding derivation cross-checked
  against the already-frozen CCR constants, the full-16-bit-operand
  semantic difference, the self-demotion consequence, and the
  privilege-check integration; updates the R0268 deferral note (marked
  closed) and the R0281 helper doc comment (explains why the helper
  stays file-local rather than being promoted).
- `src/machine/am_cpu.c` — adds 3 new handlers
  (`handle_ori_w_sr`, `handle_andi_w_sr`, `handle_eori_w_sr`),
  placed immediately after `handle_trap` (adjacent to the privilege-
  check helper and RTE, avoiding a forward declaration this codebase
  has never used, since the CCR handlers' own location earlier in the
  file precedes the helper's own definition); 3 new `k_opcode_table`
  rows; entry-count doc comment bumped 935 → 938.
- `tests/machine/test_cpu_ori.c`, `test_cpu_andi.c`, `test_cpu_eori.c`
  — **22 new tests total, EXTENDED IN PLACE**, each in a new
  `#imm,SR (R0282)` section immediately after that file's own existing
  `#imm,CCR (R0268)` section.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), `CMakeLists.txt`
(no new executables), and every other pre-R0282 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release closes the deferral R0268's own doc comment recorded,
using the privilege-check mechanism R0281 built specifically to
unblock it.
