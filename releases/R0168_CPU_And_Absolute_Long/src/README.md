# Src — R0168

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_AND_L_AL_DN_MASK`/`MATCH`
  constants and doc comment.
- `src/machine/am_cpu.c` — `handle_and_l_al_dn` (one new private
  handler, combining ADD's own R0078 Absolute Long address-computation
  shape — a single big-endian 32-bit read, no sign-extension — with
  AND's own forward-role, fixed-V/C-clear, X-untouched CCR shape); one
  new `k_opcode_table` row; entry-count comment updated to "three
  hundred and one entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.
