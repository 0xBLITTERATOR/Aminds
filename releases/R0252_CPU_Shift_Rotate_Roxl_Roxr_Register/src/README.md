# R0252 — Source Contribution

R0252 extends one existing module and two existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds two
  `AM_CPU_OPCODE_{ROXL,ROXR}_L_DN_R_MASK`/`MATCH` constant pairs
  (`MASK = 0xF1F8`, `MATCH` each mnemonic's own quick-form MATCH with
  bit 5 set) and one consolidated doc comment covering the encoding
  derivation, the 33-bit period, and the unified no-op condition
  (contrasted against ROL's/ROR's own divergent shape).
- `src/machine/am_cpu.c` — adds two new private handlers
  (`handle_roxl_l_dn_r`, `handle_roxr_l_dn_r`), each computing
  `effective_shift = orig_shift % 33` and generalizing the quick-count
  form's own rotate-through-X mechanic to any effective shift of
  1-32, with a single unified no-op branch (`shift == 0`) that sets
  `C` to mirror `X`'s own current value; two new `k_opcode_table`
  rows.
- `tests/machine/test_cpu_roxl.c` — **extended in place**.
- `tests/machine/test_cpu_roxr.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own descriptive echo strings updated to mention both quick-count and
  register-count forms.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
