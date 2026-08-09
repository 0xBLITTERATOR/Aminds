# R0004 — Source Contribution

R0004 extends two existing modules at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_NOP` and `am_cpu_execute_instruction`, the CPU's first
  real instruction fetch-decode-execute cycle. See
  `../specs/cpu_instruction_cycle.md` and `../specs/nop_semantics.md`.
- `include/aminds/am_memory.h` / `src/machine/am_memory.c` — adds
  `am_memory_read16`/`am_memory_write16`. See
  `../specs/interim_memory_word_access.md`.
- `include/aminds/am_status.h` — appends `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.

`src/machine/am_machine.c` and `include/aminds/am_machine.h` are
**not** modified by this Release — zero diff, per
[ADR-0006](../../../docs/adr/0006-cpu-level-instruction-execution-primitive.md).

No instruction other than NOP, no general vector-table exception
mechanism, and no Raspberry Pi-specific code is introduced — see the
Release Document, Section 4 ("Excluded").
