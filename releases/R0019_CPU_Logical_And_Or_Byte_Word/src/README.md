# R0019 — Source Contribution

R0019 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_AND_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_AND_W_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_OR_W_DN_DN_MASK`/`MATCH`, four new private handlers
  (`handle_and_b_dn_dn`, `handle_and_w_dn_dn`, `handle_or_b_dn_dn`,
  `handle_or_w_dn_dn`, combining the two-sided partial-width idiom
  with AND/OR's own forward register roles), and four new rows in the
  existing opcode dispatch table. See
  `../specs/logical_and_or_semantics_bw.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
AND.B/W and OR.B/W Dn,Dn touch no memory and introduce no new failure
mode. Unlike R0018, no other test file requires correction either
(confirmed via direct grep, not assumed) — see
`../specs/logical_and_or_semantics_bw.md`.

No memory-addressing form, no ANDI/ORI, no EOR-family work (already
complete, R0017/R0018), and no Raspberry Pi-specific code is
introduced — see the Release Document, Section 4 ("Excluded").
