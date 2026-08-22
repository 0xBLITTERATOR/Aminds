# R0297 — Test Contribution

**New file:** `tests/machine/test_cpu_trapv.c`, 13 checks across 4
test functions. See `specs/validation_strategy.md` for the full
breakdown.

**Corrected files** (canary-opcode migration, NOT new coverage):
`tests/machine/test_cpu_instruction_cycle.c` and
`tests/machine/test_cpu_exception.c` — both moved their own
"legally-defined-but-undecoded" canary opcode from TRAPV (`0x4E76`,
now real) to STOP (`0x4E72`), the sixth correction of this kind
(R0018, R0280, R0294, R0295, R0296). No test COUNT changed in either
file; only the literal opcode value and its own surrounding comments.
