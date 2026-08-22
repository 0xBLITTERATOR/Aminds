# R0301 — Test Contribution

**New file:** `tests/machine/test_cpu_reset_stop.c`, 20 checks across
7 test functions, bundling both mnemonics in one file following
`test_cpu_bsr_rts.c`'s own precedent. See `specs/validation_strategy.md`
for the full breakdown.

**Corrected files** (canary-opcode migration, NOT new coverage):
`tests/machine/test_cpu_instruction_cycle.c` and
`tests/machine/test_cpu_exception.c` — both moved their own
"legally-defined-but-undecoded" canary opcode from STOP (`0x4E72`,
now real) to DIVU.W Dy,Dx (`0x80C0`), the seventh correction of this
kind (R0018, R0280, R0294, R0295, R0296, R0297). No test COUNT
changed in either file; only the literal opcode value and its own
surrounding comments.
