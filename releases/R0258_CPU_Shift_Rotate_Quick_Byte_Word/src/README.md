# R0258 — Source Contribution

R0258 extends one existing module and eight existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds 16
  `AM_CPU_OPCODE_{ASL,ASR,LSL,LSR,ROL,ROR,ROXL,ROXR}_{B,W}_DN_MASK`/
  `MATCH` constant pairs (pure size-field substitution from the
  already-frozen `.L` quick-count constants) and one consolidated doc
  comment covering the encoding derivation and the ASL.B-specific
  width==data==8 boundary in full.
- `src/machine/am_cpu.c` — adds 16 new private handlers
  (`handle_{asl,asr,lsl,lsr,rol,ror,roxl,roxr}_{b,w}_dn`), each
  reusing its own `.L` sibling's formula shape with width-appropriate
  masks and shift amounts, merging the narrow-width result back into
  the destination register's own unaffected upper bits; `handle_asl_
  b_dn` additionally branches at `data == 8` to avoid an undefined
  negative shift in its own V-flag computation, matching Musashi's own
  `asl,8,s,.` guard; 16 new `k_opcode_table` rows.
- `tests/machine/test_cpu_asl.c` — **extended in place**.
- `tests/machine/test_cpu_asr.c` — **extended in place**.
- `tests/machine/test_cpu_lsl.c` — **extended in place**.
- `tests/machine/test_cpu_lsr.c` — **extended in place**.
- `tests/machine/test_cpu_rol.c` — **extended in place**.
- `tests/machine/test_cpu_ror.c` — **extended in place**.
- `tests/machine/test_cpu_roxl.c` — **extended in place**.
- `tests/machine/test_cpu_roxr.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own `COMMENT` acceptance-range wording updated.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c`, and every other pre-R0258 test file are
**not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
