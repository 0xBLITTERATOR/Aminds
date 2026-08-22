# R0295 — Test Contribution

**New file:** `tests/machine/test_cpu_tas.c`, 42 checks across 17
test functions. See `specs/validation_strategy.md` for the full
breakdown.

**Corrected files** (canary-opcode migration, NOT new coverage):
`tests/machine/test_cpu_instruction_cycle.c` and
`tests/machine/test_cpu_exception.c` — both moved their own
"legally-defined-but-undecoded" canary opcode from TAS.B Dn
(`0x4AC0`, now real) to `RTR` (`0x4E77`), the fourth correction of
this kind (R0018, R0280, R0294). No test COUNT changed in either
file; only the literal opcode value and its own surrounding comments.
