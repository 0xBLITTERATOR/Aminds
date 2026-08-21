# R0268 — Source Contribution

R0268 extends one existing module and updates three pre-existing test
files at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 3
  `AM_CPU_OPCODE_{ORI,ANDI,EORI}_B_CCR_MASK`/`MATCH` constant pairs
  (register-field-free, `MASK=0xFFFF`, matching CLR's/NOT's own AW/AL
  precedent) and one consolidated doc comment covering the encoding
  derivation, the result-becomes-CCR-directly distinction from the
  Dn-only forms, and the SR-forms-excluded rationale.
- `src/machine/am_cpu.c` — adds 3 new private handlers
  (`handle_{ori,andi,eori}_b_ccr`), each fetching an 8-bit immediate
  and combining it directly with the low byte of `cpu->sr` using the
  mnemonic's own bitwise operator, with the combined byte becoming the
  new CCR outright (no N/Z-from-result step, no unconditional V/C
  clear); the system byte is always preserved; 3 new `k_opcode_table`
  rows.
- `tests/machine/test_cpu_ori.c` — **7 new tests EXTENDED IN PLACE**,
  in their own clearly-separated `#imm,CCR` section.
- `tests/machine/test_cpu_andi.c` — **7 new tests EXTENDED IN
  PLACE**, the same structure.
- `tests/machine/test_cpu_eori.c` — **7 new tests EXTENDED IN
  PLACE**, the same structure.
- `CMakeLists.txt` — **no new executables** (all three test files
  extended in place) — only the `verify` target's own `COMMENT`/echo
  wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0268 test file OTHER than
the three extended files are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
