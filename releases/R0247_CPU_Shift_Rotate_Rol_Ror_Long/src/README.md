# R0247 — Source Contribution

R0247 extends one existing module and adds two new test executables
at the repository root:

- `include/aminds/am_cpu.h` — adds two
  `AM_CPU_OPCODE_{ROL,ROR}_L_DN_MASK`/`MATCH` constant pairs (`MASK =
  0xF1F8`, `MATCH` holding the quick-count field wildcarded to `0`,
  `tt = 11`) and one consolidated doc comment covering the encoding
  derivation and the Musashi cross-check for each formula, including
  the X-not-touched finding.
- `src/machine/am_cpu.c` — adds two new private handlers
  (`handle_rol_l_dn`, `handle_ror_l_dn`), each re-deriving its own CCR
  formula from Musashi's own reference handlers and deliberately
  omitting `AM_CPU_SR_X` from the flag-clearing mask; two new
  `k_opcode_table` rows; entry-count comment updated to "four hundred
  and sixty-five entries".
- `tests/machine/test_cpu_rol.c` — **new file**.
- `tests/machine/test_cpu_ror.c` — **new file**.
- `CMakeLists.txt` — two new executable targets, two new `add_test`
  entries, new `verify` target wiring.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release.

No Raspberry Pi-specific code is introduced — see the Release
Document, Section 4 ("Excluded").
