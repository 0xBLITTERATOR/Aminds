# R0294 — Test Contribution

**New file:** `tests/machine/test_cpu_nbcd.c`, 40 checks across 16
test functions. See `specs/validation_strategy.md` for the full
breakdown.

**Corrected files** (canary-opcode migration, NOT new coverage):
`tests/machine/test_cpu_instruction_cycle.c` and
`tests/machine/test_cpu_exception.c` — both moved their own
"legally-defined-but-undecoded" canary opcode from NBCD (`0x4800`,
now real) to `TAS.B Dn` (`0x4AC0`), the third correction of this kind
(R0018, R0280, R0287). No test COUNT changed in either file; only the
literal opcode value and its own surrounding comments.
