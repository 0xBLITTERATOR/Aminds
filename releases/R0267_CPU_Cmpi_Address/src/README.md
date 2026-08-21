# R0267 — Source Contribution

R0267 extends one existing module and adds one new test file/
executable at the repository root; no pre-existing test file is
modified:

- `include/aminds/am_cpu.h` — adds 21
  `AM_CPU_OPCODE_CMPI_{B,W,L}_{AI,PI,PD,DI,IX,AW,AL}_MASK`/`MATCH`
  constant pairs (reusing MOVEA's own mode-field offset ladder
  verbatim, applied to CMPI's own Dn-form base match values) and one
  consolidated doc comment covering the encoding derivation, the CCR
  formula (unchanged from CMPI's own Dn-only forms), and the
  extension-word-ordering finding.
- `src/machine/am_cpu.c` — adds 21 new private handlers
  (`handle_cmpi_{b,w,l}_{ai,pi,pd,di,ix,aw,al}`), each fetching the
  immediate operand FIRST (right after the opcode word) before any
  addressing-mode extension word, reusing ADDA's/CMPA's own address
  computation and CMPI's own already-proven flag formula; never
  writes the destination back; 21 new `k_opcode_table` rows.
- `tests/machine/test_cpu_cmpi.c` — **NEW FILE**.
- `CMakeLists.txt` — one new executable (`add_executable`/
  `target_link_libraries`/`add_test` for `test_cpu_cmpi`), plus the
  `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0267 test file are **not**
modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
