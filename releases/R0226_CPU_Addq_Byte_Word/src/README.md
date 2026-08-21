# R0226 — Source Contribution

R0226 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` — adds the
  `AM_CPU_OPCODE_ADDQ_B_DN_MASK`/`MATCH` and
  `AM_CPU_OPCODE_ADDQ_W_DN_MASK`/`MATCH` constants and doc comment
  (`MASK = 0xF1F8` at both sizes, the same shape R0225 established).
- `src/machine/am_cpu.c` — adds `handle_addq_b_dn`, `handle_addq_w_dn`
  (two new private handlers, reusing `handle_add_b_dn_dn`'s/
  `handle_add_w_dn_dn`'s own R0013 partial-width idiom with the quick
  data value substituted for the second Dn's own value); two new
  `k_opcode_table` rows; entry-count comment updated to "three hundred
  and eighty-eight entries".

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and `CMakeLists.txt` are **not** modified by
this Release — ADDQ.B/W #<data>,Dn touches no memory and introduces no
new build target (extends the existing `test_cpu_addq` executable).

No memory-addressing form, no ADDQ-to-An, no SUBQ, and no Raspberry
Pi-specific code is introduced — see the Release Document, Section 4
("Excluded").
