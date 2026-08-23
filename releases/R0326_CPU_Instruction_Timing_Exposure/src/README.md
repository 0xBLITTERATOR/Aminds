# R0326 — Source Contribution (planned; Gate 3 not started)

Nothing has been implemented: R0326 is at the end of its design phase.
The planned change set, fixed by `../specs/instruction_timing_semantics.md`
and ADR-0014 (Proposed):

- `docs/adr/0014-cpu-instruction-timing-exposure.md` — **NEW ADR**
  (Proposed; note its numbering preamble — the timed-bus-path ADR
  becomes ADR-0015).
- `include/aminds/am_cpu.h` — `am_cpu_timing_kind_t`;
  `am_cpu_instruction_timing_t` (four `uint16_t`, no padding);
  `last_instruction_timing` on `am_cpu_t`; contract doc comments.
- `src/machine/am_cpu.c` —
  - `timing_publish` (the field's only writer; success paths only);
  - the vector→Table 8-14 mapping in `am_cpu_raise_exception`
    (instruction-originated vectors only; 24–31 deliberately excluded
    pending H-6);
  - the 50(4/7)/H-8 publication in `am_cpu_raise_address_error`;
  - `publishes_timing` appended to `am_cpu_opcode_entry_t`, with an
    explicit fourth initializer on all 1,165 rows (`1u` for the ≈21
    proof-set rows, `0u` elsewhere — completeness enforced by
    `-Wextra -Werror`);
  - the dispatcher backstop in `am_cpu_execute_instruction`
    (UNAVAILABLE after any successful execution of an ungated row);
  - `am_cpu_reset` clearing the field to NONE;
  - proof-set publications (NOP; MOVE.L Dn,(An); MOVE.W (An),Dn; the
    Bcc family via `resolve_conditional_branch`; LSL.W #q,Dn; DIVU
    Dn-form; STOP; TRAP needs its gate only) with constants citing
    their F-10 cells.
- `CMakeLists.txt` — two new test executables; the access-count
  target's `--wrap` link options with a comment citing spec Sec 7.

Zero diff (to be verified at Gate 4): `am_memory.*`, `am_chipset.*`,
`am_timing.*`, `am_machine.*`, `am_status.h`, `src/hal/**`,
`src/bootstrap/**`, and all 88 pre-existing test files.

No Raspberry Pi-specific code is introduced.
