# R0251 — Source Contribution

R0251 extends one existing module and two existing test files at the
repository root — no new build targets:

- `include/aminds/am_cpu.h` — adds two
  `AM_CPU_OPCODE_{ROL,ROR}_L_DN_R_MASK`/`MATCH` constant pairs (`MASK
  = 0xF1F8`, `MATCH` each mnemonic's own quick-form MATCH with bit 5
  set) and one consolidated doc comment covering the encoding
  derivation, the genuinely different two-way branch shape, and the
  subtle `orig_shift == 32` special state.
- `src/machine/am_cpu.c` — adds two new private handlers
  (`handle_rol_l_dn_r`, `handle_ror_l_dn_r`), each implementing the
  two-way branch (`orig_shift == 0` early return vs. the
  `effective_shift == 0`-or-not inner split) re-derived from Musashi's
  own `,32,r` reference handlers, deliberately never clearing or
  setting `AM_CPU_SR_X`; two new `k_opcode_table` rows.
- `tests/machine/test_cpu_rol.c` — **extended in place**.
- `tests/machine/test_cpu_ror.c` — **extended in place**.
- `CMakeLists.txt` — no new executables; only the `verify` target's
  own descriptive echo strings updated to mention both quick-count and
  register-count forms.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
