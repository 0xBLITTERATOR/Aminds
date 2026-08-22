# R0281 — Source Contribution

R0281 extends one existing module's own behavior and corrects six
pre-existing tests across two files — no new files, no new
executables, no new opcode-table rows:

- `src/machine/am_cpu.c` — adds a new file-local `static` helper,
  `enforce_supervisor_or_raise_privilege_violation` (inserted
  immediately before `handle_rte`'s own definition, with a doc
  comment covering its own return-value contract, its file-local
  scope rationale, and the frame-shape-reused-from-ILLEGAL note), and
  modifies `handle_rte` to call it as the very first statement,
  returning immediately if it fires.
- `include/aminds/am_cpu.h` — doc comment update only: the existing
  `*** RTE's own real-hardware privilege requirement ... is NOT
  enforced by this Release ***` paragraph (R0279) is marked closed
  with a pointer to `handle_rte`'s own updated doc comment. No new
  opcode constants — `AM_CPU_OPCODE_RTE_MASK`/`MATCH` are unchanged.
- `tests/machine/test_cpu_exception.c` — **extended in place**: 4 new
  tests in a dedicated "Privilege Violation" section, plus 5
  pre-existing RTE tests corrected to set Supervisor before their own
  call, plus the file's own top doc comment updated to mention the
  R0281 extension.
- `tests/machine/test_cpu_trap.c` — 1 pre-existing test corrected for
  the same reason.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, `docs/adr/` (no new ADR), `CMakeLists.txt`
(no new executables), and every other pre-R0281 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").

This Release is the third to extend R0279's own `am_cpu_raise_
exception` primitive, per ADR-0009's own Future Implications section
— and the first of the three to add zero new dispatch-table rows.
