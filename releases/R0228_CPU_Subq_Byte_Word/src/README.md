# R0228 — Source Contribution

R0228 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_SUBQ_B_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_SUBQ_W_DN_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8` at both sizes, the same shape R0227 established).
- `src/machine/am_cpu.c` — adds `handle_subq_b_dn`, `handle_subq_w_dn`
  (two new private handlers, reusing `handle_sub_b_dn_dn`'s/
  `handle_sub_w_dn_dn`'s own R0014 partial-width idiom with the quick
  data value substituted for the source Dn's own value); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and ninety-one entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — SUBQ.B/W #<data>,Dn touches no memory and introduces no
new build target (extends the existing `test_cpu_subq` executable).

No memory-addressing form, no SUBQ-to-An, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
