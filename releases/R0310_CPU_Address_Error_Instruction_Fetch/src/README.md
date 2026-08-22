# R0310 — Source Contribution

R0310 extends two existing modules, adds one new ADR, and corrects
one pre-existing test file:

- `docs/adr/0010-address-error-group-0-exception-frame.md` — **NEW
  ADR**, documenting the Group-0 frame decision, the alternatives
  considered, and the deliberately conservative instruction-fetch-
  only scope.
- `include/aminds/am_cpu.h` — adds `am_cpu_raise_address_error`'s own
  declaration and full doc comment (frame layout, push order, the
  disclosed IR placeholder, parameter semantics); corrects `am_cpu_
  execute_instruction`'s own doc comment, which had claimed no
  alignment check was performed on `cpu->pc`.
- `src/machine/am_cpu.c` — adds `am_cpu_raise_address_error`,
  implemented immediately after `am_cpu_raise_exception`; adds one
  new check as `am_cpu_execute_instruction`'s own first line (an odd
  `pc` raises Address Error before the opcode read is attempted).
- `tests/machine/test_cpu_address_error.c` — **NEW FILE**, 26 checks
  across 11 test functions.
- `tests/machine/test_cpu_addx_subx.c` — **CORRECTED**: two odd
  `cpu.pc` values (arbitrary opcode-placement addresses, harmless
  before this Release) moved to the nearest even address.
- `CMakeLists.txt` — **one new executable** (`test_cpu_address_error`)
  — added to `add_executable`, `target_link_libraries`, `add_test`,
  and the `verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every OTHER pre-R0310 test file
(beyond the one intentional correction above) are **not** modified by
this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
