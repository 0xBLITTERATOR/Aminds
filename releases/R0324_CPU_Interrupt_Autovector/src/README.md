# R0324 — Source Contribution

- `docs/adr/0012-autovectored-interrupt-entry.md` — **NEW ADR**,
  documenting the mechanism-vs-wiring distinction, the API's own
  ownership of the priority comparison, the composition-over-
  duplication decision (and the structural evidence for why the
  intermediate CPU state it produces is unobservable), and the full
  scope boundary — the product of two Opus architecture-review passes.
- `include/aminds/am_cpu.h` — adds `am_cpu_request_autovector_
  interrupt`'s own declaration and full doc comment, placed
  immediately after `am_cpu_raise_address_error`'s own declaration.
- `src/machine/am_cpu.c` — adds `am_cpu_request_autovector_interrupt`,
  implemented immediately after `am_cpu_raise_address_error`. Composes
  `am_cpu_raise_exception` verbatim for the frame push; `am_cpu_raise_
  exception` itself is unmodified (now has 8 call sites, 7 pre-existing
  plus this Release's own single internal one).
- `tests/machine/test_cpu_interrupt.c` — **NEW FILE**, 73 checks
  across 14 test functions.
- `CMakeLists.txt` — **one new executable**
  (`test_cpu_interrupt`) — added to `add_executable`,
  `target_link_libraries`, `add_test`, and the `verify` target's own
  `COMMAND`/`DEPENDS`/`COMMENT` lists.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `src/hal/**`, and every pre-R0324 test file
are **not** modified by this Release (zero diff, independently
verified).

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
