# R0227 — Source Contribution

R0227 extends one existing module at the repository root, and one
build-system file:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_SUBQ_L_DN_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8`, the same shape ADDQ.L (R0225) established, bit 8
  set as the SUBQ discriminator).
- `src/machine/am_cpu.c` — adds `handle_subq_l_dn` (one new private
  handler, reusing `handle_sub_l_dn_dn`'s own R0011 CCR formula
  unchanged, with the quick data value substituted for the source
  Dn's own value), one new `k_opcode_table` row; entry-count comment
  updated to "three hundred and eighty-nine entries".
- `CMakeLists.txt` — new `test_cpu_subq` executable, `add_test`
  registration, and `verify` custom-target wiring.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
SUBQ.L #<data>,Dn touches no memory and introduces no new failure
mode.

No memory-addressing form, no SUBQ-to-An, no SUBQ.B/W, and no
Raspberry Pi-specific code is introduced — see the Release Document,
Section 4 ("Excluded").
