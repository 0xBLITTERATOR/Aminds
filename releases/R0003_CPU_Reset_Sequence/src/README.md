# R0003 — Source Contribution

R0003 rewrites two of R0002's placeholder subsystems at the repository
root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — real MC68000
  register file and the RESET exception sequence. See
  `../specs/cpu_register_model.md` and
  `../specs/reset_exception_sequence.md`.
- `include/aminds/am_memory.h` / `src/machine/am_memory.c` — interim
  flat backing store and big-endian 32-bit accessors. See
  `../specs/interim_memory_model.md`.

It also makes a one-line change to `src/machine/am_machine.c`, updating
the `am_cpu_reset` call site for its new signature (ADR-0005).

No other R0002 deliverable is modified. No instruction decoding,
interrupts, DMA, historical memory map, or Raspberry Pi-specific code
is introduced — see the Release Document, Section 4 ("Excluded").
