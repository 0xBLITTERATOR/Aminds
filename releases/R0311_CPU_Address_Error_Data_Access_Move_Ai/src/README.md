# R0311 — Source Contribution

R0311 extends one existing module and adds one new ADR:

- `docs/adr/0011-data-access-alignment-wrapper-layer.md` — **NEW
  ADR**, documenting the CPU-level wrapper-layer decision, the
  alternatives considered, and the deliberately conservative
  four-handler slice.
- `src/machine/am_cpu.c` — adds four new file-local `static` wrapper
  functions (`data_read16`, `data_read32`, `data_write16`,
  `data_write32`) plus a small `data_access_function_code` helper,
  inserted immediately after `write_address_register`; converts four
  existing handlers (`handle_move_w_ai_dn`, `handle_move_l_ai_dn`,
  `handle_move_w_dn_ai`, `handle_move_l_dn_ai`) to the new uniform
  three-line wrapper-call pattern.
- `tests/machine/test_cpu_address_error_data.c` — **NEW FILE**, 22
  checks across 8 test functions.
- `CMakeLists.txt` — **one new executable**
  (`test_cpu_address_error_data`) — added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's own
  `COMMAND`/`DEPENDS`/`COMMENT` lists.

`include/aminds/am_cpu.h` is **not** modified — the four new wrapper
functions are file-local, requiring no header declaration.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0311 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
