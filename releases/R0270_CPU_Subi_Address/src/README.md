# R0270 — Source Contribution

R0270 extends one existing module and updates one pre-existing test
file at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 21
  `AM_CPU_OPCODE_SUBI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/`MATCH`
  constant pairs (reusing MOVEA's own mode-field offset ladder
  verbatim, applied to SUBI's own Dn-form base match values) and one
  consolidated doc comment covering the encoding derivation, the
  write-back mechanics, and the "pure composition of three already-
  proven mechanisms" rationale.
- `src/machine/am_cpu.c` — adds 21 new private handlers
  (`handle_subi_{b,w,l}_{ai,pi,pd,di,ix,aw,al}`), each fetching the
  immediate operand FIRST (right after the opcode word, per CMPI's
  own R0267 proven ordering), reading the destination, subtracting the
  immediate, and writing the result back to the SAME address, with
  SUBI's own already-proven X-mirrors-C CCR formula; 21 new
  `k_opcode_table` rows.
- `tests/machine/test_cpu_subi.c` — **20 new tests EXTENDED IN
  PLACE**, in their own clearly-separated addressing-mode section.
- `CMakeLists.txt` — **no new executables** (`test_cpu_subi` extended
  in place) — only the `verify` target's own `COMMENT`/echo wording
  updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0270 test file OTHER than
`test_cpu_subi.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
