# R0225 — Source Contribution

R0225 extends one existing module at the repository root, and one
build-system file:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_ADDQ_L_DN_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8`, the same shape used throughout this project for a
  structurally different reason — see `../specs/addq_semantics.md`).
- `src/machine/am_cpu.c` — adds `handle_addq_l_dn` (one new private
  handler, reusing R0010's own `handle_add_l_dn_dn` CCR formula
  unchanged, with the quick data value substituted for the second
  Dn's own value), one new `k_opcode_table` row; entry-count comment
  updated to "three hundred and eighty-six entries".
- `CMakeLists.txt` — new `test_cpu_addq` executable, `add_test`
  registration, and `verify` custom-target wiring.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, and `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
ADDQ.L #<data>,Dn touches no memory and introduces no new failure
mode.

No memory-addressing form, no ADDQ-to-An, no SUBQ, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
