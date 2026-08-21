# Src — R0224

Changes confined to:

- `include/aminds/am_cpu.h` — `AM_CPU_OPCODE_EOR_B_DN_AL_MASK`/`MATCH`
  and `AM_CPU_OPCODE_EOR_W_DN_AL_MASK`/`MATCH` constants and doc
  comment (`MASK = 0xF1FF` at both sizes, the same shape R0221-R0223
  established).
- `src/machine/am_cpu.c` — `handle_eor_b_dn_al`, `handle_eor_w_dn_al`
  (two new private handlers, reusing `am_memory_read32`/`read8`/
  `write8`/`read16`/`write16` unchanged, with NO
  `read_address_register` call at either size, combining R0223's own
  single-32-bit-read no-sign-extension address computation with AND's/
  OR's own narrow-width write-direction idiom); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and eighty-five entries".

No changes to `src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h`/`.c`,
`src/hal/rpi4/`, or `CMakeLists.txt`.

**With this Release, `am_cpu.c`'s own `k_opcode_table` contains every
opcode row EOR's own entire addressing-mode surface requires.**
