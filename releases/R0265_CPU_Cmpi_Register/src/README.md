# R0265 — Source Contribution

R0265 extends one existing module and updates one pre-existing test
file at the repository root; no new files or executables:

- `include/aminds/am_cpu.h` — adds 3
  `AM_CPU_OPCODE_CMPI_{B,W,L}_DN_MASK`/`MATCH` constant pairs (a
  genuinely new opcode nibble, `0000`, never touched by any prior
  Release) and one consolidated doc comment covering the encoding
  derivation, the CCR findings (reused verbatim from CMP), and the
  detailed reasoning for why CMPI is a distinct opcode from the
  already-implemented CMP-general-immediate-EA shape rather than a
  duplicate.
- `src/machine/am_cpu.c` — adds 3 new private handlers
  (`handle_cmpi_{b,w,l}_dn`), each reusing `handle_cmp_{b,w,l}_imm_
  dn`'s own flag-computation body verbatim, with the destination
  register extracted from bits 2-0 (CMPI's own encoding) rather than
  bits 11-9 (CMP's general-opcode encoding); 3 new `k_opcode_table`
  rows.
- `tests/machine/test_cpu_cmp.c` — **12 new tests EXTENDED IN
  PLACE**, in their own clearly-separated section using new opcode-
  builder helpers (`cmpi_{b,w,l}_opcode`) distinct from the
  pre-existing `cmp_{b,w,l}_imm_opcode` helpers.
- `CMakeLists.txt` — **no new executables** (`test_cpu_cmp` extended
  in place) — only the `verify` target's own `COMMENT`/echo wording
  updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every pre-R0265 test file OTHER than
`test_cpu_cmp.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
