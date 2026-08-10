# R0018 — Source Contribution

R0018 extends one existing module at the repository root:

- `include/aminds/am_cpu.h` / `src/machine/am_cpu.c` — adds
  `AM_CPU_OPCODE_EOR_B_DN_DN_MASK`/`MATCH`,
  `AM_CPU_OPCODE_EOR_W_DN_DN_MASK`/`MATCH`, two new private handlers
  (`handle_eor_b_dn_dn`, `handle_eor_w_dn_dn`, combining the
  two-sided partial-width idiom with EOR's own reversed register
  roles, with `reg_src`/`reg_dst` deliberately named and commented to
  keep the role reversal unmissable at narrow width), and two new
  rows in the existing opcode dispatch table. See
  `../specs/logical_eor_semantics_bw.md`.

R0018 also corrects one existing test file:

- `tests/machine/test_cpu_cmp.c` — `OPCODE_CMP_OPMODE_100_SHAPE`'s
  comment and `test_cmp_does_not_misdecode_opmode_100_shaped_opcode`'s
  body are updated in place: opcode `0xB100` is EOR.B Dn,Dn's own real
  opcode, not a rejected shape. The session's first cross-mnemonic
  "own regression opcode now real" correction - see
  `../specs/logical_eor_semantics_bw.md`.

`src/machine/am_machine.c`, `include/aminds/am_machine.h`,
`include/aminds/am_status.h`, `include/aminds/am_memory.h` /
`src/machine/am_memory.c` are **not** modified by this Release —
EOR.B/W Dn,Dn touches no memory and introduces no new failure mode.

No memory-addressing form, no AND.B/W or OR.B/W (each mnemonic's own
separately deferred second wave), no ANDI/ORI/EORI, no CMPM, and no
Raspberry Pi-specific code is introduced — see the Release Document,
Section 4 ("Excluded").
