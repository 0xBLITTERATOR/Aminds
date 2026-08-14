# Src — R0103

Changes confined to:

- `include/aminds/am_cpu.h` — `am_cpu_execute_instruction`'s own
  signature and doc comment (Params section rewritten to explain the
  non-const rationale).
- `src/machine/am_cpu.c` — the `am_cpu_opcode_handler_t` typedef, all
  203 opcode handler function signatures, `am_cpu_execute_instruction`'s
  own definition, and removal of all `(am_memory_t *)memory` casts and
  their 27 accompanying stale explanatory comment blocks.
- `CMakeLists.txt` — release counter strings and a brief scope comment
  next to the `aminds_machine` library target.

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`, or
any file under `tests/`.
